#include "dorian/render/gpu_context.hpp"

#include <utility>

namespace dorian::render {

GpuContext::GpuContext(SDL_Window* window, SDL_GPUDevice* device) noexcept
    : window_(window), device_(device) {}

GpuContext::~GpuContext() {
    reset();
}

GpuContext::GpuContext(GpuContext&& other) noexcept
    : window_(std::exchange(other.window_, nullptr)),
      device_(std::exchange(other.device_, nullptr)) {}

GpuContext& GpuContext::operator=(GpuContext&& other) noexcept {
    if (this != &other) {
        reset();
        window_ = std::exchange(other.window_, nullptr);
        device_ = std::exchange(other.device_, nullptr);
    }
    return *this;
}

void GpuContext::reset() noexcept {
    if (device_ != nullptr && window_ != nullptr) {
        SDL_ReleaseWindowFromGPUDevice(device_, window_);
    }
    if (device_ != nullptr) {
        SDL_DestroyGPUDevice(device_);
        device_ = nullptr;
    }
    if (window_ != nullptr) {
        SDL_DestroyWindow(window_);
        window_ = nullptr;
    }
}

std::optional<GpuContext> GpuContext::create(const WindowConfig& config, std::string& out_error) {
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) {
        out_error = std::string("SDL_Init failed: ") + SDL_GetError();
        return std::nullopt;
    }

    const SDL_WindowFlags flags =
        SDL_WINDOW_RESIZABLE | (config.hidden ? SDL_WINDOW_HIDDEN : 0);

    SDL_Window* window =
        SDL_CreateWindow(std::string(config.title).c_str(), config.width, config.height, flags);
    if (window == nullptr) {
        out_error = std::string("SDL_CreateWindow failed: ") + SDL_GetError();
        SDL_Quit();
        return std::nullopt;
    }

    const SDL_GPUShaderFormat formats =
        SDL_GPU_SHADERFORMAT_DXIL | SDL_GPU_SHADERFORMAT_SPIRV | SDL_GPU_SHADERFORMAT_MSL;

    SDL_GPUDevice* device = SDL_CreateGPUDevice(formats, config.debug_gpu, nullptr);
    if (device == nullptr) {
        out_error = std::string("SDL_CreateGPUDevice failed: ") + SDL_GetError();
        SDL_DestroyWindow(window);
        SDL_Quit();
        return std::nullopt;
    }

    if (!SDL_ClaimWindowForGPUDevice(device, window)) {
        out_error = std::string("SDL_ClaimWindowForGPUDevice failed: ") + SDL_GetError();
        SDL_DestroyGPUDevice(device);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return std::nullopt;
    }

    // Low-latency swapchain pacing: clean VSYNC by default (locks perfectly to 60/120/144/200Hz),
    // or MAILBOX when uncapped benchmarking is requested.
    (void)SDL_SetGPUAllowedFramesInFlight(device, 2);
    if (!config.vsync &&
        SDL_WindowSupportsGPUPresentMode(device, window, SDL_GPU_PRESENTMODE_MAILBOX)) {
        (void)SDL_SetGPUSwapchainParameters(
            device, window, SDL_GPU_SWAPCHAINCOMPOSITION_SDR, SDL_GPU_PRESENTMODE_MAILBOX);
    }

    return GpuContext(window, device);
}

std::string_view GpuContext::driver_name() const noexcept {
    if (device_ == nullptr) {
        return "none";
    }
    const char* name = SDL_GetGPUDeviceDriver(device_);
    return name != nullptr ? std::string_view(name) : std::string_view("unknown");
}

} // namespace dorian::render
