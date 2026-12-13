#include "campfire_scene.hpp"

#include "dorian/assets/sprite_atlas.hpp"
#include "dorian/core/fixed_timestep.hpp"
#include "dorian/core/version.hpp"
#include "dorian/input/input_state.hpp"
#include "dorian/render/gpu_context.hpp"
#include "dorian/render/pastel_renderer.hpp"
#include "dorian/render/sprite_batch.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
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
    if (keys[SDL_SCANCODE_E]) mask |= action_bit(Action::CallDhurwin);
    if (keys[SDL_SCANCODE_F]) mask |= action_bit(Action::Interact);
    return mask;
}

struct CliOptions {
    bool smoke_test{false};
    std::string capture_scene;
    std::string capture_out{"captures/campfire_ridge.png"};
    int capture_scale{2};
    int capture_frames{18};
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
    const auto atlas_json_path = asset_root / "atlases/campfire_poc.json";
    auto atlas = dorian::assets::SpriteAtlas::load_from_file(atlas_json_path.string(), err);
    if (!atlas.has_value()) {
        std::cerr << "[dorian] Atlas load error: " << err << '\n';
        gpu.reset();
        SDL_Quit();
        return 1;
    }

    const dorian::render::PastelAssetPaths asset_paths{
        asset_root / "atlases/campfire_poc.png",
        asset_root / "textures/monet_ridge_sky.png",
        asset_root / "textures/cold_press_paper_albedo.png",
        asset_root / "textures/cold_press_paper_tooth.png",
    };

    auto renderer = dorian::render::PastelRenderer::create(*gpu, asset_paths, err);
    if (!renderer.has_value()) {
        std::cerr << "[dorian] PastelRenderer init error: " << err << '\n';
        gpu.reset();
        SDL_Quit();
        return 1;
    }

    dorian::game::CampfireScene scene;
    if (!scene.init(*atlas, err)) {
        std::cerr << "[dorian] Scene init error: " << err << '\n';
        gpu.reset();
        SDL_Quit();
        return 1;
    }

    dorian::render::SpriteBatchQueue batch;
    batch.reserve(1024U);
    dorian::input::InputState input_state;

    dorian::render::FrameParams frame_params{};
    frame_params.palette = dorian::render::ActPalette::Act23DhurwinPastel;
    frame_params.paper_opacity = 0.14f;
    frame_params.crayon_jitter_scale = 1.0f;
    frame_params.warmth = 82.0f;
    frame_params.dread = 12.0f;

    auto sync_lighting = [&](float alpha) {
        const auto light = scene.lighting(alpha);
        frame_params.time_sec = light.elapsed_sec;
        frame_params.camera_pos = light.camera_pos;
        frame_params.fire_screen_px = light.fire_screen_px;
        frame_params.fire_radius_px = light.fire_radius_px;
        frame_params.fire_intensity = light.fire_intensity;
        frame_params.dhurwin_screen_px = light.dhurwin_screen_px;
        frame_params.dhurwin_radius_px = light.dhurwin_radius_px;
        frame_params.call_dhurwin_pulse = light.call_dhurwin_pulse;
    };

    if (cli.smoke_test) {
        constexpr float dt = static_cast<float>(dorian::core::FixedTimestep::kDefaultFixedDt);
        input_state.advance_frame(0U, dt);
        scene.fixed_update(input_state, dt);
        sync_lighting(1.0f);
        scene.build_batch(*atlas, batch, 1.0f);
        const bool ok = renderer->render_to_swapchain(batch, frame_params);
        std::cout << "[dorian] 5-pass PastelRenderer GPU smoke-test: " << (ok ? "PASS" : "FAIL")
                  << '\n';
        renderer.reset();
        gpu.reset();
        SDL_Quit();
        return ok ? 0 : 1;
    }

    if (!cli.capture_scene.empty()) {
        if (cli.capture_scene == "campfire_frost") {
            frame_params.palette = dorian::render::ActPalette::Act1WhiteExpanse;
            frame_params.warmth = 16.0f;
            frame_params.dread = 68.0f;
        } else if (cli.capture_scene == "campfire_monet") {
            frame_params.palette = dorian::render::ActPalette::PrologueMonet;
        } else if (cli.capture_scene == "campfire_dawn") {
            frame_params.palette = dorian::render::ActPalette::Act5EpilogueDawn;
        } else if (cli.capture_scene != "campfire_ridge") {
            std::cerr << "[dorian] Unknown scene id '" << cli.capture_scene
                      << "'. Available: campfire_ridge, campfire_frost, campfire_monet, campfire_dawn\n";
            renderer.reset();
            gpu.reset();
            SDL_Quit();
            return 1;
        }

        if (cli.palette_override >= 0) {
            frame_params.palette = static_cast<dorian::render::ActPalette>(cli.palette_override);
        }
        if (cli.warmth_override >= 0.0f) {
            frame_params.warmth = cli.warmth_override;
        }
        if (cli.dread_override >= 0.0f) {
            frame_params.dread = cli.dread_override;
        }

        constexpr float dt = static_cast<float>(dorian::core::FixedTimestep::kDefaultFixedDt);
        for (int f = 0; f < cli.capture_frames; ++f) {
            input_state.advance_frame(0U, dt);
            scene.fixed_update(input_state, dt);
        }
        sync_lighting(1.0f);
        scene.build_batch(*atlas, batch, 1.0f);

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

    std::cout << "[dorian] Controls: WASD/Arrows move | Space/Shift climb | E Call Dhurwin | "
                 "F5 reload HLSL | 1-4 Act LUT | J toggle boil | F frost/dread | [ ] paper | F12 PNG\n";

    dorian::core::FixedTimestep timestep{};
    Uint64 last_ns = SDL_GetTicksNS();
    bool running = true;
    bool frost_preview = false;

    while (running) {
        SDL_Event ev{};
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_EVENT_QUIT) {
                running = false;
            } else if (ev.type == SDL_EVENT_KEY_DOWN && !ev.key.repeat) {
                switch (ev.key.key) {
                    case SDLK_ESCAPE:
                        running = false;
                        break;
                    case SDLK_F5: {
                        std::string reload_err;
                        if (renderer->reload_shaders(reload_err)) {
                            std::cout << "[dorian] HLSL shaders hot-reloaded cleanly!\n";
                        } else {
                            std::cerr << "[dorian] Shader hot-reload failed (kept previous):\n"
                                      << reload_err << '\n';
                        }
                        break;
                    }
                    case SDLK_1:
                        frame_params.palette = dorian::render::ActPalette::PrologueMonet;
                        std::cout << "[dorian] Palette -> Prologue: Monet Night\n";
                        break;
                    case SDLK_2:
                        frame_params.palette = dorian::render::ActPalette::Act1WhiteExpanse;
                        std::cout << "[dorian] Palette -> Act I: White Expanse\n";
                        break;
                    case SDLK_3:
                        frame_params.palette = dorian::render::ActPalette::Act23DhurwinPastel;
                        std::cout << "[dorian] Palette -> Acts II-III: Dhurwin Pastel\n";
                        break;
                    case SDLK_4:
                        frame_params.palette = dorian::render::ActPalette::Act5EpilogueDawn;
                        std::cout << "[dorian] Palette -> Act V: Epilogue Dawn\n";
                        break;
                    case SDLK_J:
                        frame_params.crayon_jitter_scale =
                            frame_params.crayon_jitter_scale > 0.5f ? 0.0f : 1.0f;
                        std::cout << "[dorian] Crayon boil jitter -> "
                                  << (frame_params.crayon_jitter_scale > 0.5f ? "ON (7 FPS)" : "OFF")
                                  << '\n';
                        break;
                    case SDLK_F:
                        frost_preview = !frost_preview;
                        frame_params.warmth = frost_preview ? 16.0f : 82.0f;
                        frame_params.dread = frost_preview ? 68.0f : 12.0f;
                        std::cout << "[dorian] Hypothermia/Dread overlay -> "
                                  << (frost_preview ? "ACTIVE" : "CALM") << '\n';
                        break;
                    case SDLK_LEFTBRACKET:
                        frame_params.paper_opacity = std::max(0.08f, frame_params.paper_opacity - 0.02f);
                        std::cout << "[dorian] Paper grain opacity -> " << frame_params.paper_opacity
                                  << '\n';
                        break;
                    case SDLK_RIGHTBRACKET:
                        frame_params.paper_opacity = std::min(0.22f, frame_params.paper_opacity + 0.02f);
                        std::cout << "[dorian] Paper grain opacity -> " << frame_params.paper_opacity
                                  << '\n';
                        break;
                    case SDLK_F12: {
                        std::string cap_err;
                        if (renderer->capture_to_png(
                                batch, frame_params, "captures/live_capture.png", 2, cap_err)) {
                            std::cout << "[dorian] Saved captures/live_capture.png\n";
                        } else {
                            std::cerr << "[dorian] Screenshot failed: " << cap_err << '\n';
                        }
                        break;
                    }
                    default:
                        break;
                }
            }
        }

        const Uint64 now_ns = SDL_GetTicksNS();
        const double frame_dt = static_cast<double>(now_ns - last_ns) * 1e-9;
        last_ns = now_ns;

        const auto ticks = timestep.advance(frame_dt);
        const dorian::input::ActionMask action_mask = poll_keyboard_actions();
        constexpr float dt = static_cast<float>(dorian::core::FixedTimestep::kDefaultFixedDt);
        for (std::uint32_t t = 0; t < ticks; ++t) {
            input_state.advance_frame(action_mask, dt);
            scene.fixed_update(input_state, dt);
        }

        const float alpha = static_cast<float>(timestep.interpolation_alpha());
        sync_lighting(alpha);
        scene.build_batch(*atlas, batch, alpha);
        renderer->render_to_swapchain(batch, frame_params);
    }

    renderer.reset();
    gpu.reset();
    SDL_Quit();
    return 0;
}
