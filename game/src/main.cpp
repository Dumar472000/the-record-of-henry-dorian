#include "dorian/core/fixed_timestep.hpp"
#include "dorian/core/version.hpp"
#include "dorian/render/gpu_context.hpp"

#include <SDL3/SDL.h>

#include <iostream>
#include <string>
#include <string_view>

int main(int argc, char* argv[]) {
    bool smoke_test = false;
    for (int i = 1; i < argc; ++i) {
        if (std::string_view(argv[i]) == "--smoke-test") {
            smoke_test = true;
        }
    }

    dorian::render::WindowConfig cfg{};
    cfg.title = dorian::core::kProjectTitle;
    cfg.hidden = smoke_test;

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

    // Prussian Midnight (#181C32) from ART_BIBLE.md (never #000000)
    constexpr float kPrussianR = 24.0f / 255.0f;
    constexpr float kPrussianG = 28.0f / 255.0f;
    constexpr float kPrussianB = 50.0f / 255.0f;

    if (smoke_test) {
        const bool ok = gpu->render_clear_frame(kPrussianR, kPrussianG, kPrussianB, 1.0f);
        std::cout << "[dorian] GPU smoke-test frame: " << (ok ? "PASS" : "FAIL") << '\n';
        gpu.reset();
        SDL_Quit();
        return ok ? 0 : 1;
    }

    dorian::core::FixedTimestep timestep{};
    Uint64 last_ns = SDL_GetTicksNS();
    bool running = true;

    while (running) {
        SDL_Event ev{};
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_EVENT_QUIT) {
                running = false;
            } else if (ev.type == SDL_EVENT_KEY_DOWN && ev.key.key == SDLK_ESCAPE) {
                running = false;
            }
        }

        const Uint64 now_ns = SDL_GetTicksNS();
        const double frame_dt = static_cast<double>(now_ns - last_ns) * 1e-9;
        last_ns = now_ns;

        const auto ticks = timestep.advance(frame_dt);
        for (std::uint32_t t = 0; t < ticks; ++t) {
            // Phase 1 ECS fixed_update() will run here at locked 60 Hz
        }

        gpu->render_clear_frame(kPrussianR, kPrussianG, kPrussianB, 1.0f);
    }

    gpu.reset();
    SDL_Quit();
    return 0;
}
