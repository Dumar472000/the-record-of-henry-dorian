#pragma once

#include <SDL3/SDL.h>

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace dorian::render {

struct WindowConfig {
    std::string_view title{"The Record of Henry Dorian"};
    int width{960};   // 2x clean integer scale of 480x270 internal FBO
    int height{540};
    bool hidden{false};
    bool debug_gpu{true};
};

/// Move-only RAII wrapper for SDL3 video + modern SDL_GPUDevice lifecycle.
class GpuContext {
public:
    static std::optional<GpuContext> create(const WindowConfig& config, std::string& out_error);

    ~GpuContext();

    GpuContext(const GpuContext&) = delete;
    GpuContext& operator=(const GpuContext&) = delete;
    GpuContext(GpuContext&& other) noexcept;
    GpuContext& operator=(GpuContext&& other) noexcept;

    /// Renders a single clear-color frame using our Prussian Midnight (#181C32) wet-ink tone.
    bool render_clear_frame(float r, float g, float b, float a) noexcept;

    [[nodiscard]] SDL_Window* window() const noexcept { return window_; }
    [[nodiscard]] SDL_GPUDevice* device() const noexcept { return device_; }
    [[nodiscard]] std::string_view driver_name() const noexcept;

private:
    GpuContext(SDL_Window* window, SDL_GPUDevice* device) noexcept;
    void reset() noexcept;

    SDL_Window* window_{nullptr};
    SDL_GPUDevice* device_{nullptr};
};

} // namespace dorian::render
