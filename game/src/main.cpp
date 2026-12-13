#include "act1_presenter.hpp"
#include "day5_presenter.hpp"
#include "debug_tuner.hpp"
#include "prologue_presenter.hpp"

#include "dorian/assets/sprite_atlas.hpp"
#include "dorian/audio/audio_engine.hpp"
#include "dorian/core/fixed_timestep.hpp"
#include "dorian/core/version.hpp"
#include "dorian/gameplay/scene_manager.hpp"
#include "dorian/input/input_state.hpp"
#include "dorian/render/gpu_context.hpp"
#include "dorian/render/pastel_renderer.hpp"
#include "dorian/render/sprite_batch.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace {

double query_window_refresh_hz(SDL_Window* window) noexcept {
    if (window == nullptr) {
        return 60.0;
    }
    const SDL_DisplayID display_id = SDL_GetDisplayForWindow(window);
    if (display_id != 0) {
        const SDL_DisplayMode* mode = SDL_GetCurrentDisplayMode(display_id);
        if (mode != nullptr && mode->refresh_rate >= 24.0f && mode->refresh_rate <= 500.0f) {
            return static_cast<double>(mode->refresh_rate);
        }
    }
    return 60.0;
}

std::filesystem::path resolve_asset_root() {
    if (std::filesystem::exists("game/assets")) {
        return std::filesystem::path("game/assets");
    }
#ifdef DORIAN_SOURCE_DIR
    const auto repo_assets = std::filesystem::path(DORIAN_SOURCE_DIR) / "game/assets";
    if (std::filesystem::exists(repo_assets)) {
        return repo_assets;
    }
#endif
    return std::filesystem::path("assets");
}

dorian::input::ActionMask poll_keyboard_actions() noexcept {
    const bool* keys = SDL_GetKeyboardState(nullptr);
    if (keys == nullptr) {
        return 0U;
    }

    using dorian::input::Action;
    using dorian::input::action_bit;
    dorian::input::ActionMask mask = 0U;

    if (keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP]) mask |= action_bit(Action::MoveUp);
    if (keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN]) mask |= action_bit(Action::MoveDown);
    if (keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_LEFT]) mask |= action_bit(Action::MoveLeft);
    if (keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_RIGHT]) mask |= action_bit(Action::MoveRight);
    if (keys[SDL_SCANCODE_SPACE] || keys[SDL_SCANCODE_LSHIFT] || keys[SDL_SCANCODE_RSHIFT]) {
        mask |= action_bit(Action::Climb);
    }
    if (keys[SDL_SCANCODE_F] || keys[SDL_SCANCODE_RETURN]) mask |= action_bit(Action::Interact);
    if (keys[SDL_SCANCODE_E]) mask |= action_bit(Action::CallDhurwin);
    if (keys[SDL_SCANCODE_R]) mask |= action_bit(Action::DeepBreath);
    if (keys[SDL_SCANCODE_TAB]) mask |= action_bit(Action::Journal);
    return mask;
}

template <typename SceneT, typename PresenterT>
void walk_scene_to(SceneT& scene,
                   PresenterT& presenter,
                   dorian::input::InputState& input,
                   dorian::math::Vec2 target,
                   int max_ticks = 900) {
    using dorian::input::Action;
    using dorian::input::action_bit;
    constexpr float dt = static_cast<float>(dorian::core::FixedTimestep::kDefaultFixedDt);

    for (int i = 0; i < max_ticks; ++i) {
        const auto d = target - scene.henry_pos().xy();
        if (d.length() < 8.5f) break;
        dorian::input::ActionMask mask = action_bit(Action::Climb);
        if (d.x < -3.0f) mask |= action_bit(Action::MoveLeft);
        if (d.x > 3.0f) mask |= action_bit(Action::MoveRight);
        if (d.y < -3.0f) mask |= action_bit(Action::MoveUp);
        if (d.y > 3.0f) mask |= action_bit(Action::MoveDown);
        input.advance_frame(mask, dt);
        (void)scene.fixed_update(input, dt);
        presenter.update_visuals(scene, dt);
    }
}

template <typename SceneT, typename PresenterT>
void tap_interact(SceneT& scene, PresenterT& presenter, dorian::input::InputState& input) {
    using dorian::input::Action;
    using dorian::input::action_bit;
    constexpr float dt = static_cast<float>(dorian::core::FixedTimestep::kDefaultFixedDt);

    input.advance_frame(action_bit(Action::Interact), dt);
    (void)scene.fixed_update(input, dt);
    presenter.update_visuals(scene, dt);
    input.advance_frame(0U, dt);
    (void)scene.fixed_update(input, dt);
    presenter.update_visuals(scene, dt);
}

void advance_day5_to_lit_campfire(dorian::gameplay::Day5Slice& slice,
                                  dorian::game::Day5Presenter& presenter,
                                  dorian::input::InputState& input) {
    using dorian::input::Action;
    using dorian::input::action_bit;
    constexpr float dt = static_cast<float>(dorian::core::FixedTimestep::kDefaultFixedDt);

    walk_scene_to(slice, presenter, input, slice.pickups()[0].pos.xy());
    tap_interact(slice, presenter, input);
    walk_scene_to(slice, presenter, input, slice.pickups()[1].pos.xy());
    tap_interact(slice, presenter, input);

    walk_scene_to(slice, presenter, input, slice.companion().hints[0].pos.xy());
    walk_scene_to(slice, presenter, input, slice.companion().pos.xy());
    walk_scene_to(slice, presenter, input, slice.fire_pos().xy() + dorian::math::Vec2{-22.0f, 8.0f});

    tap_interact(slice, presenter, input);

    int cooldown = 0;
    for (int t = 0; t < 600 && !slice.firecraft().lit; ++t) {
        dorian::input::ActionMask mask = action_bit(Action::DeepBreath);
        if (cooldown == 0 && std::fabs(slice.firecraft().cursor_pos - 0.5f) < 0.08f) {
            mask |= action_bit(Action::Interact);
            cooldown = 16;
        } else if (cooldown > 0) {
            --cooldown;
        }
        input.advance_frame(mask, dt);
        (void)slice.fixed_update(input, dt);
        presenter.update_visuals(slice, dt);
    }

    for (int t = 0; t < 90; ++t) {
        input.advance_frame(0U, dt);
        (void)slice.fixed_update(input, dt);
        presenter.update_visuals(slice, dt);
    }
}

void advance_prologue_to_open_trunk(dorian::gameplay::PrologueScene& scene,
                                    dorian::game::ProloguePresenter& presenter,
                                    dorian::input::InputState& input) {
    using dorian::input::Action;
    using dorian::input::action_bit;
    constexpr float dt = static_cast<float>(dorian::core::FixedTimestep::kDefaultFixedDt);

    walk_scene_to(scene, presenter, input, scene.rear_tire_pos().xy());
    tap_interact(scene, presenter, input);
    walk_scene_to(scene, presenter, input, scene.front_tire_pos().xy());
    tap_interact(scene, presenter, input);

    for (int i = 0; i < 65; ++i) {
        input.advance_frame(action_bit(Action::DeepBreath), dt);
        (void)scene.fixed_update(input, dt);
        presenter.update_visuals(scene, dt);
    }

    walk_scene_to(scene, presenter, input, scene.trunk_pos().xy());
    tap_interact(scene, presenter, input);
    tap_interact(scene, presenter, input);
}

void advance_act1_to_crimson_rabbit(dorian::gameplay::Act1HollowScene& scene,
                                    dorian::game::Act1Presenter& presenter,
                                    dorian::input::InputState& input) {
    constexpr float dt = static_cast<float>(dorian::core::FixedTimestep::kDefaultFixedDt);
    input.advance_frame(0U, dt);
    (void)scene.fixed_update(input, dt);
    presenter.update_visuals(scene, dt);

    walk_scene_to(scene, presenter, input, scene.wraps_pos().xy());
    tap_interact(scene, presenter, input);

    walk_scene_to(scene, presenter, input, {368.0f, 412.0f});
    walk_scene_to(scene, presenter, input, {368.0f, 320.0f});
    walk_scene_to(scene, presenter, input, {560.0f, 290.0f});
    walk_scene_to(scene, presenter, input, {560.0f, 224.0f});
    walk_scene_to(scene, presenter, input, scene.rabbit_pos().xy() + dorian::math::Vec2{-22.0f, 12.0f});
}

struct CliOptions {
    bool smoke_test{false};
    bool debug_gpu{false};
    bool bench_vsync{false};
    int bench_frames{0};
    std::string start_scene{"prologue_monet"};
    std::string capture_scene;
    std::string capture_out{"captures/prologue_road.png"};
    int capture_scale{2};
    int capture_frames{24};
    int palette_override{-1};
    float warmth_override{-1.0f};
    float dread_override{-1.0f};
};

CliOptions parse_cli(int argc, char* argv[]) {
    CliOptions opts{};
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg(argv[i]);
        if (arg == "--smoke-test") {
            opts.smoke_test = true;
        } else if (arg == "--debug-gpu") {
            opts.debug_gpu = true;
        } else if (arg == "--bench-vsync") {
            opts.bench_vsync = true;
        } else if (arg == "--bench-frames" && i + 1 < argc) {
            opts.bench_frames = std::clamp(std::atoi(argv[++i]), 1, 2000);
        } else if (arg == "--start-scene" && i + 1 < argc) {
            opts.start_scene = argv[++i];
        } else if (arg == "--capture-scene" && i + 1 < argc) {
            opts.capture_scene = argv[++i];
        } else if (arg == "--out" && i + 1 < argc) {
            opts.capture_out = argv[++i];
        } else if (arg == "--scale" && i + 1 < argc) {
            opts.capture_scale = std::clamp(std::atoi(argv[++i]), 1, 8);
        } else if (arg == "--frame" && i + 1 < argc) {
            opts.capture_frames = std::clamp(std::atoi(argv[++i]), 0, 600);
        } else if (arg == "--palette" && i + 1 < argc) {
            opts.palette_override = std::clamp(std::atoi(argv[++i]), 0, 3);
        } else if (arg == "--warmth" && i + 1 < argc) {
            opts.warmth_override =
                std::clamp(static_cast<float>(std::atof(argv[++i])), 0.0f, 100.0f);
        } else if (arg == "--dread" && i + 1 < argc) {
            opts.dread_override =
                std::clamp(static_cast<float>(std::atof(argv[++i])), 0.0f, 100.0f);
        }
    }
    return opts;
}

std::optional<dorian::gameplay::SceneId> parse_scene_id(std::string_view name) noexcept {
    if (name == "prologue" || name == "prologue_monet") {
        return dorian::gameplay::SceneId::PrologueMonetNight;
    }
    if (name == "act1" || name == "act1_hollow") {
        return dorian::gameplay::SceneId::Act1HollowRavens;
    }
    if (name == "day5" || name == "day5_hollow" || name == "act2") {
        return dorian::gameplay::SceneId::Act2Day5Hint;
    }
    return std::nullopt;
}

} // namespace

int main(int argc, char* argv[]) {
    const CliOptions cli = parse_cli(argc, argv);
    const bool headless_mode = cli.smoke_test || !cli.capture_scene.empty();

    dorian::render::WindowConfig cfg{};
    cfg.title = dorian::core::kProjectTitle;
    cfg.width = 960;
    cfg.height = 540;
    cfg.hidden = headless_mode;
    cfg.debug_gpu = cli.debug_gpu;
    cfg.vsync = (cli.bench_frames == 0) || cli.bench_vsync;

    std::string err;
    auto gpu = dorian::render::GpuContext::create(cfg, err);
    if (!gpu.has_value()) {
        std::cerr << "[dorian] Fatal startup error: " << err << '\n';
        return 1;
    }

    std::cout << "[dorian] " << dorian::core::kProjectTitle << " v"
              << dorian::core::kVersionMajor << '.' << dorian::core::kVersionMinor << '.'
              << dorian::core::kVersionPatch << " | SDL_GPU driver: " << gpu->driver_name()
              << '\n';

    const auto asset_root = resolve_asset_root();

    auto prologue_atlas = dorian::assets::SpriteAtlas::load_from_file(
        (asset_root / "atlases/prologue.json").string(), err);
    if (!prologue_atlas.has_value()) {
        std::cerr << "[dorian] Prologue atlas load error: " << err << '\n';
        gpu.reset();
        SDL_Quit();
        return 1;
    }
    auto act1_atlas = dorian::assets::SpriteAtlas::load_from_file(
        (asset_root / "atlases/act1_hollow.json").string(), err);
    if (!act1_atlas.has_value()) {
        std::cerr << "[dorian] Act I atlas load error: " << err << '\n';
        gpu.reset();
        SDL_Quit();
        return 1;
    }
    auto day5_atlas = dorian::assets::SpriteAtlas::load_from_file(
        (asset_root / "atlases/day5_slice.json").string(), err);
    if (!day5_atlas.has_value()) {
        std::cerr << "[dorian] Day 5 atlas load error: " << err << '\n';
        gpu.reset();
        SDL_Quit();
        return 1;
    }

    const dorian::render::PastelAssetPaths initial_paths{
        asset_root / "atlases/prologue.png",
        asset_root / "textures/monet_night_sky.png",
        asset_root / "textures/cold_press_paper_albedo.png",
        asset_root / "textures/cold_press_paper_tooth.png",
        asset_root / "textures/journal_spread.png",
    };

    auto renderer = dorian::render::PastelRenderer::create(*gpu, initial_paths, err);
    if (!renderer.has_value()) {
        std::cerr << "[dorian] PastelRenderer init error: " << err << '\n';
        gpu.reset();
        SDL_Quit();
        return 1;
    }

    dorian::game::ProloguePresenter prologue_presenter;
    dorian::game::Act1Presenter act1_presenter;
    dorian::game::Day5Presenter day5_presenter;
    if (!prologue_presenter.init(*prologue_atlas, err) ||
        !act1_presenter.init(*act1_atlas, err) ||
        !day5_presenter.init(*day5_atlas, err)) {
        std::cerr << "[dorian] Presenter init error: " << err << '\n';
        renderer.reset();
        gpu.reset();
        SDL_Quit();
        return 1;
    }

    dorian::gameplay::SceneManager scene_mgr;
    dorian::gameplay::SceneId loaded_gpu_scene = dorian::gameplay::SceneId::PrologueMonetNight;

    auto ensure_scene_gpu_assets = [&](dorian::gameplay::SceneId id, std::string& out_err) -> bool {
        if (id == loaded_gpu_scene) {
            return true;
        }
        std::filesystem::path atlas_png;
        std::filesystem::path sky_png;
        switch (id) {
            case dorian::gameplay::SceneId::PrologueMonetNight:
                atlas_png = asset_root / "atlases/prologue.png";
                sky_png = asset_root / "textures/monet_night_sky.png";
                prologue_presenter.reset_visuals();
                break;
            case dorian::gameplay::SceneId::Act1HollowRavens:
                atlas_png = asset_root / "atlases/act1_hollow.png";
                sky_png = asset_root / "textures/monet_blizzard_sky.png";
                act1_presenter.reset_visuals();
                break;
            case dorian::gameplay::SceneId::Act2Day5Hint:
                atlas_png = asset_root / "atlases/day5_slice.png";
                sky_png = asset_root / "textures/monet_ridge_sky.png";
                day5_presenter.reset_visuals();
                break;
        }
        if (!renderer->set_scene_textures(atlas_png, sky_png, out_err)) {
            return false;
        }
        loaded_gpu_scene = id;
        return true;
    };

    dorian::render::SpriteBatchQueue batch;
    batch.reserve(4096U);
    dorian::input::InputState input_state;

    dorian::render::FrameParams frame_params{};
    frame_params.palette = dorian::render::ActPalette::PrologueMonet;
    frame_params.paper_opacity = 0.14f;
    frame_params.crayon_jitter_scale = 1.0f;

    auto update_active_presenter = [&](float dt, float alpha = 1.0f) noexcept {
        switch (scene_mgr.active_scene()) {
            case dorian::gameplay::SceneId::PrologueMonetNight:
                prologue_presenter.update_visuals(scene_mgr.prologue(), dt, alpha);
                break;
            case dorian::gameplay::SceneId::Act1HollowRavens:
                act1_presenter.update_visuals(scene_mgr.act1(), dt, alpha);
                break;
            case dorian::gameplay::SceneId::Act2Day5Hint:
                day5_presenter.update_visuals(scene_mgr.day5(), dt, alpha);
                break;
        }
    };

    auto sync_and_build_active = [&](float alpha,
                                     bool preserve_manual_palette,
                                     float snap_scale) noexcept {
        const auto saved_pal = frame_params.palette;
        switch (scene_mgr.active_scene()) {
            case dorian::gameplay::SceneId::PrologueMonetNight:
                prologue_presenter.sync_frame_params(
                    scene_mgr.prologue(), frame_params, alpha, scene_mgr.transition_fade(), snap_scale);
                if (preserve_manual_palette) frame_params.palette = saved_pal;
                prologue_presenter.build_batch(
                    scene_mgr.prologue(), *prologue_atlas, batch, alpha, snap_scale);
                break;
            case dorian::gameplay::SceneId::Act1HollowRavens:
                act1_presenter.sync_frame_params(
                    scene_mgr.act1(), frame_params, alpha, scene_mgr.transition_fade(), snap_scale);
                if (preserve_manual_palette) frame_params.palette = saved_pal;
                act1_presenter.build_batch(
                    scene_mgr.act1(), *act1_atlas, batch, alpha, snap_scale);
                break;
            case dorian::gameplay::SceneId::Act2Day5Hint:
                day5_presenter.sync_frame_params(
                    scene_mgr.day5(), frame_params, alpha, snap_scale);
                frame_params.palette =
                    preserve_manual_palette ? saved_pal : dorian::render::ActPalette::Act23DhurwinPastel;
                frame_params.collapse_fade =
                    std::max(frame_params.collapse_fade, scene_mgr.transition_fade());
                day5_presenter.build_batch(
                    scene_mgr.day5(), *day5_atlas, batch, alpha, snap_scale);
                break;
        }
    };

    if (cli.smoke_test) {
        constexpr float dt = static_cast<float>(dorian::core::FixedTimestep::kDefaultFixedDt);
        bool ok = true;
        for (const auto id : {dorian::gameplay::SceneId::PrologueMonetNight,
                              dorian::gameplay::SceneId::Act1HollowRavens,
                              dorian::gameplay::SceneId::Act2Day5Hint}) {
            scene_mgr.jump_to_scene(id);
            if (!ensure_scene_gpu_assets(id, err)) {
                std::cerr << "[dorian] Smoke texture swap error: " << err << '\n';
                ok = false;
                break;
            }
            input_state.advance_frame(0U, dt);
            (void)scene_mgr.fixed_update(input_state, dt);
            update_active_presenter(dt);
            const float render_scale = static_cast<float>(renderer->sync_target_scale());
            sync_and_build_active(1.0f, false, render_scale);
            if (!renderer->render_to_swapchain(batch, frame_params)) {
                ok = false;
                break;
            }
        }
        std::cout << "[dorian] 5-pass PastelRenderer 3-scene GPU smoke-test: "
                  << (ok ? "PASS" : "FAIL") << '\n';
        renderer.reset();
        gpu.reset();
        SDL_Quit();
        return ok ? 0 : 1;
    }

    if (cli.bench_frames > 0) {
        const auto bench_id =
            parse_scene_id(cli.start_scene).value_or(dorian::gameplay::SceneId::Act2Day5Hint);
        scene_mgr.jump_to_scene(bench_id);
        if (!ensure_scene_gpu_assets(bench_id, err)) {
            std::cerr << "[dorian] Bench texture swap error: " << err << '\n';
            return 1;
        }
        constexpr float dt = static_cast<float>(dorian::core::FixedTimestep::kDefaultFixedDt);
        double sim_ms_sum = 0.0;
        double batch_ms_sum = 0.0;
        double gpu_ms_sum = 0.0;
        std::vector<double> frame_times_ms;
        frame_times_ms.reserve(static_cast<std::size_t>(cli.bench_frames));
        std::size_t last_quads = 0U;

        const float bench_scale = static_cast<float>(renderer->sync_target_scale());
        // Warmup 8 frames so swapchain/D3D12 PSO caches settle before measuring steady-state pacing
        for (int w = 0; w < 8; ++w) {
            input_state.advance_frame(dorian::input::action_bit(dorian::input::Action::MoveRight), dt);
            (void)scene_mgr.fixed_update(input_state, dt);
            update_active_presenter(dt);
            sync_and_build_active(1.0f, false, bench_scale);
            (void)renderer->render_to_swapchain(batch, frame_params);
        }

        const Uint64 t_total0 = SDL_GetTicksNS();
        for (int f = 0; f < cli.bench_frames; ++f) {
            const Uint64 t0 = SDL_GetTicksNS();
            const dorian::input::ActionMask mask =
                dorian::input::action_bit(dorian::input::Action::MoveRight);
            input_state.advance_frame(mask, dt);
            (void)scene_mgr.fixed_update(input_state, dt);
            update_active_presenter(dt);
            const Uint64 t1 = SDL_GetTicksNS();
            sync_and_build_active(1.0f, false, bench_scale);
            const Uint64 t2 = SDL_GetTicksNS();
            (void)renderer->render_to_swapchain(batch, frame_params);
            const Uint64 t3 = SDL_GetTicksNS();

            sim_ms_sum += static_cast<double>(t1 - t0) * 1e-6;
            batch_ms_sum += static_cast<double>(t2 - t1) * 1e-6;
            gpu_ms_sum += static_cast<double>(t3 - t2) * 1e-6;
            frame_times_ms.push_back(static_cast<double>(t3 - t0) * 1e-6);
            last_quads = batch.vertices().size() / 4U;
        }
        const double total_ms = static_cast<double>(SDL_GetTicksNS() - t_total0) * 1e-6;
        const double n = static_cast<double>(cli.bench_frames);
        std::sort(frame_times_ms.begin(), frame_times_ms.end());
        auto pct = [&](double p) -> double {
            const std::size_t idx = std::min(
                frame_times_ms.size() - 1U,
                static_cast<std::size_t>(p * static_cast<double>(frame_times_ms.size() - 1U)));
            return frame_times_ms[idx];
        };
        std::cout << "[bench] scene=" << dorian::gameplay::scene_id_name(bench_id)
                  << " vsync=" << (cfg.vsync ? 1 : 0)
                  << " hz=" << query_window_refresh_hz(gpu->window())
                  << " frames=" << cli.bench_frames << " quads=" << last_quads
                  << " avg_sim=" << (sim_ms_sum / n) << "ms"
                  << " avg_batch=" << (batch_ms_sum / n) << "ms"
                  << " avg_present=" << (gpu_ms_sum / n) << "ms"
                  << " avg_total=" << (total_ms / n) << "ms ("
                  << (1000.0 / std::max(0.001, total_ms / n)) << " FPS)"
                  << " p50=" << pct(0.50) << "ms"
                  << " p95=" << pct(0.95) << "ms"
                  << " p99=" << pct(0.99) << "ms"
                  << " max=" << frame_times_ms.back() << "ms\n";
        renderer.reset();
        gpu.reset();
        SDL_Quit();
        return 0;
    }

    if (!cli.capture_scene.empty()) {
        constexpr float dt = static_cast<float>(dorian::core::FixedTimestep::kDefaultFixedDt);
        bool manual_palette = false;

        if (cli.capture_scene == "prologue_road") {
            scene_mgr.jump_to_scene(dorian::gameplay::SceneId::PrologueMonetNight);
            for (int f = 0; f < cli.capture_frames; ++f) {
                input_state.advance_frame(0U, dt);
                (void)scene_mgr.fixed_update(input_state, dt);
                update_active_presenter(dt);
            }
        } else if (cli.capture_scene == "prologue_trunk") {
            scene_mgr.jump_to_scene(dorian::gameplay::SceneId::PrologueMonetNight);
            advance_prologue_to_open_trunk(scene_mgr.prologue(), prologue_presenter, input_state);
        } else if (cli.capture_scene == "act1_wake") {
            scene_mgr.jump_to_scene(dorian::gameplay::SceneId::Act1HollowRavens);
            for (int f = 0; f < cli.capture_frames; ++f) {
                input_state.advance_frame(0U, dt);
                (void)scene_mgr.fixed_update(input_state, dt);
                update_active_presenter(dt);
            }
        } else if (cli.capture_scene == "act1_crimson_trail") {
            scene_mgr.jump_to_scene(dorian::gameplay::SceneId::Act1HollowRavens);
            advance_act1_to_crimson_rabbit(scene_mgr.act1(), act1_presenter, input_state);
        } else if (cli.capture_scene == "act1_cold_fire") {
            scene_mgr.jump_to_scene(dorian::gameplay::SceneId::Act1HollowRavens);
            auto& a1 = scene_mgr.act1();
            walk_scene_to(a1, act1_presenter, input_state, a1.wraps_pos().xy());
            tap_interact(a1, act1_presenter, input_state);
            walk_scene_to(a1, act1_presenter, input_state, a1.twigs()[0].pos.xy());
            tap_interact(a1, act1_presenter, input_state);
            walk_scene_to(a1, act1_presenter, input_state, a1.firepit_pos().xy() + dorian::math::Vec2{-18.0f, 8.0f});
            tap_interact(a1, act1_presenter, input_state);
            for (int f = 0; f < 18; ++f) {
                input_state.advance_frame(0U, dt);
                (void)a1.fixed_update(input_state, dt);
                act1_presenter.update_visuals(a1, dt);
            }
        } else if (cli.capture_scene == "act1_journal") {
            scene_mgr.jump_to_scene(dorian::gameplay::SceneId::PrologueMonetNight);
            advance_prologue_to_open_trunk(scene_mgr.prologue(), prologue_presenter, input_state);
            scene_mgr.jump_to_scene(dorian::gameplay::SceneId::Act1HollowRavens);
            advance_act1_to_crimson_rabbit(scene_mgr.act1(), act1_presenter, input_state);
            tap_interact(scene_mgr.act1(), act1_presenter, input_state);
            scene_mgr.act1().set_journal_open(true);
            frame_params.palette = dorian::render::ActPalette::Act5EpilogueDawn;
            manual_palette = true;
        } else if (cli.capture_scene == "day5_hollow") {
            scene_mgr.jump_to_scene(dorian::gameplay::SceneId::Act2Day5Hint);
            frame_params.palette = dorian::render::ActPalette::Act1WhiteExpanse;
            manual_palette = true;
            for (int f = 0; f < cli.capture_frames; ++f) {
                input_state.advance_frame(0U, dt);
                (void)scene_mgr.fixed_update(input_state, dt);
                update_active_presenter(dt);
            }
        } else if (cli.capture_scene == "day5_campfire" || cli.capture_scene == "campfire_ridge") {
            scene_mgr.jump_to_scene(dorian::gameplay::SceneId::Act2Day5Hint);
            advance_day5_to_lit_campfire(scene_mgr.day5(), day5_presenter, input_state);
        } else if (cli.capture_scene == "day5_journal") {
            scene_mgr.jump_to_scene(dorian::gameplay::SceneId::Act2Day5Hint);
            frame_params.palette = dorian::render::ActPalette::Act5EpilogueDawn;
            manual_palette = true;
            advance_day5_to_lit_campfire(scene_mgr.day5(), day5_presenter, input_state);
            scene_mgr.day5().set_journal_open(true);
        } else if (cli.capture_scene == "day5_frost" || cli.capture_scene == "campfire_frost") {
            scene_mgr.jump_to_scene(dorian::gameplay::SceneId::Act2Day5Hint);
            frame_params.palette = dorian::render::ActPalette::Act1WhiteExpanse;
            manual_palette = true;
            scene_mgr.day5().survival().warmth = 16.0f;
            scene_mgr.day5().survival().dread = 72.0f;
            for (int f = 0; f < cli.capture_frames; ++f) {
                input_state.advance_frame(0U, dt);
                (void)scene_mgr.fixed_update(input_state, dt);
                update_active_presenter(dt);
            }
        } else {
            std::cerr << "[dorian] Unknown scene id '" << cli.capture_scene
                      << "'. Available: prologue_road, prologue_trunk, act1_wake, "
                         "act1_crimson_trail, act1_cold_fire, act1_journal, day5_hollow, "
                         "day5_campfire, day5_journal, day5_frost\n";
            renderer.reset();
            gpu.reset();
            SDL_Quit();
            return 1;
        }

        if (!ensure_scene_gpu_assets(scene_mgr.active_scene(), err)) {
            std::cerr << "[dorian] Capture scene texture error: " << err << '\n';
            renderer.reset();
            gpu.reset();
            SDL_Quit();
            return 1;
        }

        const float cap_scale = static_cast<float>(
            std::clamp(cli.capture_scale, 1, dorian::render::PastelRenderer::kMaxRenderScale));
        sync_and_build_active(1.0f, manual_palette, cap_scale);
        if (cli.palette_override >= 0) {
            frame_params.palette = static_cast<dorian::render::ActPalette>(cli.palette_override);
        }
        if (cli.warmth_override >= 0.0f) frame_params.warmth = cli.warmth_override;
        if (cli.dread_override >= 0.0f) frame_params.dread = cli.dread_override;

        if (cli.capture_out.empty()) {
            std::cerr << "[dorian] --out path cannot be empty\n";
            renderer.reset();
            gpu.reset();
            SDL_Quit();
            return 1;
        }
        if (!renderer->capture_to_png(batch, frame_params, cli.capture_out, cli.capture_scale, err)) {
            std::cerr << "[dorian] Capture failed: " << err << '\n';
            renderer.reset();
            gpu.reset();
            SDL_Quit();
            return 1;
        }
        std::cout << "[dorian] Captured scene '" << cli.capture_scene << "' ("
                  << (dorian::render::kInternalWidth * cli.capture_scale) << 'x'
                  << (dorian::render::kInternalHeight * cli.capture_scale) << ") -> "
                  << cli.capture_out << '\n';
        renderer.reset();
        gpu.reset();
        SDL_Quit();
        return 0;
    }

    // Interactive Playable Mode: start at requested scene (default: Prologue -> Act I -> Act II)
    const auto start_id =
        parse_scene_id(cli.start_scene).value_or(dorian::gameplay::SceneId::PrologueMonetNight);
    scene_mgr.jump_to_scene(start_id);
    if (!ensure_scene_gpu_assets(start_id, err)) {
        std::cerr << "[dorian] Failed loading starting scene textures: " << err << '\n';
        renderer.reset();
        gpu.reset();
        SDL_Quit();
        return 1;
    }

    dorian::audio::AudioEngine audio;
    std::string audio_err;
    if (audio.init(audio_err)) {
        std::cout << "[dorian] Procedural miniaudio DSP soundscape active (48 kHz)\n";
    } else {
        std::cerr << "[dorian] Audio unavailable (continuing silently): " << audio_err << '\n';
    }

    dorian::game::DebugTuner tuner;
    (void)tuner.init(*gpu, renderer->swapchain_format());

    std::cout << "[dorian] Phase 4A Campaign | Start: " << dorian::gameplay::scene_id_name(start_id)
              << " | WASD move | Space climb | F interact/flint | R deep breath | E call Dhurwin | "
                 "Tab journal | F1 live tuner | F5 reload HLSL | F12 PNG\n";

    dorian::core::FixedTimestep timestep{};
    double refresh_dt = 1.0 / query_window_refresh_hz(gpu->window());
    Uint64 last_ns = SDL_GetTicksNS();
    bool running = true;
    float master_volume = 0.65f;
    bool reload_shaders_req = false;
    bool reset_req = false;
    bool palette_manual_override = false;
    std::optional<dorian::gameplay::SceneId> jump_scene_req;

    while (running) {
        SDL_Event ev{};
        while (SDL_PollEvent(&ev)) {
            tuner.process_event(ev);
            if (ev.type == SDL_EVENT_QUIT) {
                running = false;
            } else if (ev.type == SDL_EVENT_WINDOW_DISPLAY_CHANGED) {
                refresh_dt = 1.0 / query_window_refresh_hz(gpu->window());
            } else if (ev.type == SDL_EVENT_KEY_DOWN && !ev.key.repeat) {
                switch (ev.key.key) {
                    case SDLK_ESCAPE:
                        if (scene_mgr.journal_open()) {
                            scene_mgr.set_journal_open(false);
                        } else if (scene_mgr.firecraft_active()) {
                            scene_mgr.cancel_firecraft();
                        } else {
                            running = false;
                        }
                        break;
                    case SDLK_F1:
                        tuner.toggle();
                        break;
                    case SDLK_F5:
                        reload_shaders_req = true;
                        break;
                    case SDLK_1:
                        frame_params.palette = dorian::render::ActPalette::PrologueMonet;
                        palette_manual_override = true;
                        break;
                    case SDLK_2:
                        frame_params.palette = dorian::render::ActPalette::Act1WhiteExpanse;
                        palette_manual_override = true;
                        break;
                    case SDLK_3:
                        frame_params.palette = dorian::render::ActPalette::Act23DhurwinPastel;
                        palette_manual_override = true;
                        break;
                    case SDLK_4:
                        frame_params.palette = dorian::render::ActPalette::Act5EpilogueDawn;
                        palette_manual_override = true;
                        break;
                    case SDLK_J:
                        frame_params.crayon_jitter_scale =
                            frame_params.crayon_jitter_scale > 0.5f ? 0.0f : 1.0f;
                        break;
                    case SDLK_LEFTBRACKET:
                        frame_params.paper_opacity = std::max(0.08f, frame_params.paper_opacity - 0.02f);
                        break;
                    case SDLK_RIGHTBRACKET:
                        frame_params.paper_opacity = std::min(0.22f, frame_params.paper_opacity + 0.02f);
                        break;
                    case SDLK_F12: {
                        std::string cap_err;
                        if (renderer->capture_to_png(
                                batch, frame_params, "captures/live_capture.png", 2, cap_err)) {
                            std::cout << "[dorian] Saved captures/live_capture.png\n";
                        }
                        break;
                    }
                    default:
                        break;
                }
            }
        }

        if (reload_shaders_req) {
            reload_shaders_req = false;
            std::string reload_err;
            if (renderer->reload_shaders(reload_err)) {
                std::cout << "[dorian] HLSL shaders hot-reloaded cleanly!\n";
            } else {
                std::cerr << "[dorian] Shader hot-reload failed (kept previous):\n"
                          << reload_err << '\n';
            }
        }

        if (jump_scene_req.has_value()) {
            const auto target = *jump_scene_req;
            jump_scene_req.reset();
            scene_mgr.jump_to_scene(target);
            palette_manual_override = false;
            std::string swap_err;
            if (!ensure_scene_gpu_assets(target, swap_err)) {
                std::cerr << "[dorian] Scene swap error: " << swap_err << '\n';
            }
        }

        if (reset_req) {
            reset_req = false;
            const auto cur = scene_mgr.active_scene();
            scene_mgr.jump_to_scene(cur, true);
            palette_manual_override = false;
            if (cur == dorian::gameplay::SceneId::PrologueMonetNight) prologue_presenter.reset_visuals();
            if (cur == dorian::gameplay::SceneId::Act1HollowRavens) act1_presenter.reset_visuals();
            if (cur == dorian::gameplay::SceneId::Act2Day5Hint) day5_presenter.reset_visuals();
        }

        const Uint64 now_ns = SDL_GetTicksNS();
        double frame_dt = static_cast<double>(now_ns - last_ns) * 1e-9;
        last_ns = now_ns;

        // Snap Windows DWM VBlank wakeup jitter (+-22%) to exact monitor refresh period
        // so FixedTimestep alpha and camera render_dt advance at a rock-solid constant stride.
        if (cfg.vsync && refresh_dt > 0.0) {
            if (std::fabs(frame_dt - refresh_dt) <= refresh_dt * 0.22) {
                frame_dt = refresh_dt;
            } else if (std::fabs(frame_dt - refresh_dt * 2.0) <= refresh_dt * 0.22) {
                frame_dt = refresh_dt * 2.0;
            }
        }

        const auto ticks = timestep.advance(frame_dt);
        const dorian::input::ActionMask action_mask =
            tuner.wants_keyboard() ? 0U : poll_keyboard_actions();
        constexpr float dt = static_cast<float>(dorian::core::FixedTimestep::kDefaultFixedDt);
        for (std::uint32_t t = 0; t < ticks; ++t) {
            input_state.advance_frame(action_mask, dt);
            const auto cues = scene_mgr.fixed_update(input_state, dt);
            if (scene_mgr.scene_changed_this_tick()) {
                palette_manual_override = false;
                std::string swap_err;
                if (!ensure_scene_gpu_assets(scene_mgr.active_scene(), swap_err)) {
                    std::cerr << "[dorian] Scene transition texture error: " << swap_err << '\n';
                }
            }
            audio.trigger_cues(cues);
        }

        // Update camera & cosmetic weather at native display refresh rate (silky 60-240+ FPS!)
        const float alpha = static_cast<float>(timestep.interpolation_alpha());
        const float render_dt = std::clamp(static_cast<float>(frame_dt), 0.0f, 0.05f);
        update_active_presenter(render_dt, alpha);

        // Update continuous procedural audio parameters per active scene
        dorian::audio::AmbientAudioParams amb{};
        amb.master_volume = master_volume;
        switch (scene_mgr.active_scene()) {
            case dorian::gameplay::SceneId::PrologueMonetNight:
                amb.wind_exposure = 0.18f;
                amb.fire_proximity = 0.0f;
                amb.dread_0_to_100 = scene_mgr.prologue().dread();
                break;
            case dorian::gameplay::SceneId::Act1HollowRavens:
                amb.wind_exposure = scene_mgr.act1().wind_exposure();
                amb.fire_proximity = 0.0f;
                amb.dread_0_to_100 = scene_mgr.act1().survival().dread;
                break;
            case dorian::gameplay::SceneId::Act2Day5Hint: {
                const auto& d5 = scene_mgr.day5();
                const float fire_dist = (d5.henry_pos().xy() - d5.fire_pos().xy()).length();
                amb.wind_exposure = d5.wind_exposure();
                amb.fire_proximity =
                    d5.firecraft().lit ? std::clamp(1.0f - fire_dist / 160.0f, 0.0f, 1.0f) : 0.0f;
                amb.dread_0_to_100 = d5.survival().dread;
                break;
            }
        }
        audio.set_ambient(amb);

        const float render_scale = static_cast<float>(renderer->sync_target_scale());
        sync_and_build_active(alpha, palette_manual_override, render_scale);

        dorian::render::DebugOverlayFn overlay_fn;
        if (tuner.visible()) {
            overlay_fn = [&](SDL_GPUCommandBuffer* cmd,
                             SDL_GPUTexture* swap_tex,
                             Uint32 /*w*/,
                             Uint32 /*h*/) {
                tuner.render_overlay(cmd,
                                     swap_tex,
                                     scene_mgr,
                                     frame_params,
                                     master_volume,
                                     reload_shaders_req,
                                     reset_req,
                                     jump_scene_req);
            };
        }

        renderer->render_to_swapchain(batch, frame_params, overlay_fn);
    }

    tuner.shutdown();
    audio.shutdown();
    renderer.reset();
    gpu.reset();
    SDL_Quit();
    return 0;
}
