#include "day5_presenter.hpp"
#include "debug_tuner.hpp"

#include "dorian/assets/sprite_atlas.hpp"
#include "dorian/audio/audio_engine.hpp"
#include "dorian/core/fixed_timestep.hpp"
#include "dorian/core/version.hpp"
#include "dorian/gameplay/day5_slice.hpp"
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
#include <string>
#include <string_view>

namespace {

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

void walk_slice_to(dorian::gameplay::Day5Slice& slice,
                   dorian::game::Day5Presenter& presenter,
                   dorian::input::InputState& input,
                   dorian::math::Vec2 target,
                   int max_ticks = 900) {
    using dorian::input::Action;
    using dorian::input::action_bit;
    constexpr float dt = static_cast<float>(dorian::core::FixedTimestep::kDefaultFixedDt);

    for (int i = 0; i < max_ticks; ++i) {
        const auto d = target - slice.henry_pos().xy();
        if (d.length() < 8.0f) break;
        dorian::input::ActionMask mask = action_bit(Action::Climb);
        if (d.x < -3.0f) mask |= action_bit(Action::MoveLeft);
        if (d.x > 3.0f) mask |= action_bit(Action::MoveRight);
        if (d.y < -3.0f) mask |= action_bit(Action::MoveUp);
        if (d.y > 3.0f) mask |= action_bit(Action::MoveDown);
        input.advance_frame(mask, dt);
        (void)slice.fixed_update(input, dt);
        presenter.update_visuals(slice, dt);
    }
}

void advance_to_lit_campfire(dorian::gameplay::Day5Slice& slice,
                             dorian::game::Day5Presenter& presenter,
                             dorian::input::InputState& input) {
    using dorian::input::Action;
    using dorian::input::action_bit;
    constexpr float dt = static_cast<float>(dorian::core::FixedTimestep::kDefaultFixedDt);

    // Gather bark & twigs
    walk_slice_to(slice, presenter, input, slice.pickups()[0].pos.xy());
    input.advance_frame(action_bit(Action::Interact), dt);
    (void)slice.fixed_update(input, dt);
    input.advance_frame(0U, dt);
    (void)slice.fixed_update(input, dt);

    walk_slice_to(slice, presenter, input, slice.pickups()[1].pos.xy());
    input.advance_frame(action_bit(Action::Interact), dt);
    (void)slice.fixed_update(input, dt);
    input.advance_frame(0U, dt);
    (void)slice.fixed_update(input, dt);

    // Discover Hint #0 -> meet Dhurwin -> light campfire together
    walk_slice_to(slice, presenter, input, slice.companion().hints[0].pos.xy());
    walk_slice_to(slice, presenter, input, slice.companion().pos.xy());
    walk_slice_to(slice, presenter, input, slice.fire_pos().xy() + dorian::math::Vec2{-22.0f, 8.0f});

    input.advance_frame(action_bit(Action::Interact), dt);
    (void)slice.fixed_update(input, dt);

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

    // Let Dhurwin settle peacefully beside the crackling campfire
    for (int t = 0; t < 90; ++t) {
        input.advance_frame(0U, dt);
        (void)slice.fixed_update(input, dt);
        presenter.update_visuals(slice, dt);
    }
}

struct CliOptions {
    bool smoke_test{false};
    std::string capture_scene;
    std::string capture_out{"captures/day5_campfire.png"};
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

} // namespace

int main(int argc, char* argv[]) {
    const CliOptions cli = parse_cli(argc, argv);
    const bool headless_mode = cli.smoke_test || !cli.capture_scene.empty();

    dorian::render::WindowConfig cfg{};
    cfg.title = dorian::core::kProjectTitle;
    cfg.width = 960;
    cfg.height = 540;
    cfg.hidden = headless_mode;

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
    auto atlas = dorian::assets::SpriteAtlas::load_from_file(
        (asset_root / "atlases/day5_slice.json").string(), err);
    if (!atlas.has_value()) {
        std::cerr << "[dorian] Atlas load error: " << err << '\n';
        gpu.reset();
        SDL_Quit();
        return 1;
    }

    const dorian::render::PastelAssetPaths asset_paths{
        asset_root / "atlases/day5_slice.png",
        asset_root / "textures/monet_ridge_sky.png",
        asset_root / "textures/cold_press_paper_albedo.png",
        asset_root / "textures/cold_press_paper_tooth.png",
        asset_root / "textures/journal_spread.png",
    };

    auto renderer = dorian::render::PastelRenderer::create(*gpu, asset_paths, err);
    if (!renderer.has_value()) {
        std::cerr << "[dorian] PastelRenderer init error: " << err << '\n';
        gpu.reset();
        SDL_Quit();
        return 1;
    }

    dorian::gameplay::Day5Slice slice;
    dorian::game::Day5Presenter presenter;
    if (!presenter.init(*atlas, err)) {
        std::cerr << "[dorian] Day5Presenter init error: " << err << '\n';
        renderer.reset();
        gpu.reset();
        SDL_Quit();
        return 1;
    }

    dorian::render::SpriteBatchQueue batch;
    batch.reserve(4096U);
    dorian::input::InputState input_state;

    dorian::render::FrameParams frame_params{};
    frame_params.palette = dorian::render::ActPalette::Act23DhurwinPastel;
    frame_params.paper_opacity = 0.14f;
    frame_params.crayon_jitter_scale = 1.0f;

    if (cli.smoke_test) {
        constexpr float dt = static_cast<float>(dorian::core::FixedTimestep::kDefaultFixedDt);
        input_state.advance_frame(0U, dt);
        (void)slice.fixed_update(input_state, dt);
        presenter.update_visuals(slice, dt);
        presenter.sync_frame_params(slice, frame_params, 1.0f);
        presenter.build_batch(slice, *atlas, batch, 1.0f);
        const bool ok = renderer->render_to_swapchain(batch, frame_params);
        std::cout << "[dorian] 5-pass PastelRenderer GPU smoke-test: " << (ok ? "PASS" : "FAIL")
                  << '\n';
        renderer.reset();
        gpu.reset();
        SDL_Quit();
        return ok ? 0 : 1;
    }

    if (!cli.capture_scene.empty()) {
        constexpr float dt = static_cast<float>(dorian::core::FixedTimestep::kDefaultFixedDt);
        if (cli.capture_scene == "day5_hollow") {
            frame_params.palette = dorian::render::ActPalette::Act1WhiteExpanse;
            for (int f = 0; f < cli.capture_frames; ++f) {
                input_state.advance_frame(0U, dt);
                (void)slice.fixed_update(input_state, dt);
                presenter.update_visuals(slice, dt);
            }
        } else if (cli.capture_scene == "day5_campfire" || cli.capture_scene == "campfire_ridge") {
            frame_params.palette = dorian::render::ActPalette::Act23DhurwinPastel;
            advance_to_lit_campfire(slice, presenter, input_state);
        } else if (cli.capture_scene == "day5_journal") {
            frame_params.palette = dorian::render::ActPalette::Act5EpilogueDawn;
            advance_to_lit_campfire(slice, presenter, input_state);
            slice.set_journal_open(true);
        } else if (cli.capture_scene == "day5_frost" || cli.capture_scene == "campfire_frost") {
            frame_params.palette = dorian::render::ActPalette::Act1WhiteExpanse;
            slice.survival().warmth = 16.0f;
            slice.survival().dread = 72.0f;
            for (int f = 0; f < cli.capture_frames; ++f) {
                input_state.advance_frame(0U, dt);
                (void)slice.fixed_update(input_state, dt);
                presenter.update_visuals(slice, dt);
            }
        } else {
            std::cerr << "[dorian] Unknown scene id '" << cli.capture_scene
                      << "'. Available: day5_hollow, day5_campfire, day5_journal, day5_frost\n";
            renderer.reset();
            gpu.reset();
            SDL_Quit();
            return 1;
        }

        presenter.sync_frame_params(slice, frame_params, 1.0f);
        if (cli.palette_override >= 0) {
            frame_params.palette = static_cast<dorian::render::ActPalette>(cli.palette_override);
        }
        if (cli.warmth_override >= 0.0f) frame_params.warmth = cli.warmth_override;
        if (cli.dread_override >= 0.0f) frame_params.dread = cli.dread_override;

        presenter.build_batch(slice, *atlas, batch, 1.0f);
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

    // Interactive Playable Mode: Initialize Procedural miniaudio DSP + Debug-Only ImGui Tuner (F1)
    dorian::audio::AudioEngine audio;
    std::string audio_err;
    if (audio.init(audio_err)) {
        std::cout << "[dorian] Procedural miniaudio DSP soundscape active (48 kHz)\n";
    } else {
        std::cerr << "[dorian] Audio unavailable (continuing silently): " << audio_err << '\n';
    }

    dorian::game::DebugTuner tuner;
    (void)tuner.init(*gpu, renderer->swapchain_format());

    std::cout << "[dorian] Day 5: The Hint | WASD move | Space climb | F interact/flint | "
                 "R deep breath | E call Dhurwin | Tab journal | F1 live tuner | F5 reload HLSL | F12 PNG\n";

    dorian::core::FixedTimestep timestep{};
    Uint64 last_ns = SDL_GetTicksNS();
    bool running = true;
    float master_volume = 0.65f;
    bool reload_shaders_req = false;
    bool reset_req = false;

    while (running) {
        SDL_Event ev{};
        while (SDL_PollEvent(&ev)) {
            tuner.process_event(ev);
            if (ev.type == SDL_EVENT_QUIT) {
                running = false;
            } else if (ev.type == SDL_EVENT_KEY_DOWN && !ev.key.repeat) {
                switch (ev.key.key) {
                    case SDLK_ESCAPE:
                        if (slice.journal_open()) {
                            slice.set_journal_open(false);
                        } else if (slice.firecraft().active) {
                            slice.cancel_firecraft();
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
                        break;
                    case SDLK_2:
                        frame_params.palette = dorian::render::ActPalette::Act1WhiteExpanse;
                        break;
                    case SDLK_3:
                        frame_params.palette = dorian::render::ActPalette::Act23DhurwinPastel;
                        break;
                    case SDLK_4:
                        frame_params.palette = dorian::render::ActPalette::Act5EpilogueDawn;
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

        if (reset_req) {
            reset_req = false;
            slice.reset();
            presenter.reset_visuals();
        }

        const Uint64 now_ns = SDL_GetTicksNS();
        const double frame_dt = static_cast<double>(now_ns - last_ns) * 1e-9;
        last_ns = now_ns;

        const auto ticks = timestep.advance(frame_dt);
        const dorian::input::ActionMask action_mask =
            tuner.wants_keyboard() ? 0U : poll_keyboard_actions();
        constexpr float dt = static_cast<float>(dorian::core::FixedTimestep::kDefaultFixedDt);
        for (std::uint32_t t = 0; t < ticks; ++t) {
            input_state.advance_frame(action_mask, dt);
            const auto cues = slice.fixed_update(input_state, dt);
            presenter.update_visuals(slice, dt);
            audio.trigger_cues(cues);
        }

        // Update continuous procedural audio parameters
        const float fire_dist = (slice.henry_pos().xy() - slice.fire_pos().xy()).length();
        const float fire_prox =
            slice.firecraft().lit ? std::clamp(1.0f - fire_dist / 160.0f, 0.0f, 1.0f) : 0.0f;
        audio.set_ambient(dorian::audio::AmbientAudioParams{
            slice.wind_exposure(),
            fire_prox,
            slice.survival().dread,
            master_volume,
        });

        const float alpha = static_cast<float>(timestep.interpolation_alpha());
        presenter.sync_frame_params(slice, frame_params, alpha);
        presenter.build_batch(slice, *atlas, batch, alpha);

        dorian::render::DebugOverlayFn overlay_fn;
        if (tuner.visible()) {
            overlay_fn = [&](SDL_GPUCommandBuffer* cmd,
                             SDL_GPUTexture* swap_tex,
                             Uint32 /*w*/,
                             Uint32 /*h*/) {
                tuner.render_overlay(cmd,
                                     swap_tex,
                                     slice,
                                     frame_params,
                                     master_volume,
                                     reload_shaders_req,
                                     reset_req);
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
