#pragma once

#include <SDL3/SDL.h>

#include <utility>

namespace dorian::render {

/// Generic move-only RAII handle for SDL_GPU objects tied to an SDL_GPUDevice.
template <typename Handle, void (*ReleaseFn)(SDL_GPUDevice*, Handle*)>
class GpuHandle {
public:
    GpuHandle() noexcept = default;
    GpuHandle(SDL_GPUDevice* device, Handle* handle) noexcept
        : device_(device), handle_(handle) {}

    ~GpuHandle() { reset(); }

    GpuHandle(const GpuHandle&) = delete;
    GpuHandle& operator=(const GpuHandle&) = delete;

    GpuHandle(GpuHandle&& other) noexcept
        : device_(std::exchange(other.device_, nullptr)),
          handle_(std::exchange(other.handle_, nullptr)) {}

    GpuHandle& operator=(GpuHandle&& other) noexcept {
        if (this != &other) {
            reset();
            device_ = std::exchange(other.device_, nullptr);
            handle_ = std::exchange(other.handle_, nullptr);
        }
        return *this;
    }

    void reset() noexcept {
        if (device_ != nullptr && handle_ != nullptr) {
            ReleaseFn(device_, handle_);
        }
        device_ = nullptr;
        handle_ = nullptr;
    }

    [[nodiscard]] Handle* get() const noexcept { return handle_; }
    [[nodiscard]] explicit operator bool() const noexcept { return handle_ != nullptr; }

private:
    SDL_GPUDevice* device_{nullptr};
    Handle* handle_{nullptr};
};

using GpuTexture = GpuHandle<SDL_GPUTexture, SDL_ReleaseGPUTexture>;
using GpuBuffer = GpuHandle<SDL_GPUBuffer, SDL_ReleaseGPUBuffer>;
using GpuTransferBuffer = GpuHandle<SDL_GPUTransferBuffer, SDL_ReleaseGPUTransferBuffer>;
using GpuSampler = GpuHandle<SDL_GPUSampler, SDL_ReleaseGPUSampler>;
using GpuShader = GpuHandle<SDL_GPUShader, SDL_ReleaseGPUShader>;
using GpuGraphicsPipeline = GpuHandle<SDL_GPUGraphicsPipeline, SDL_ReleaseGPUGraphicsPipeline>;
using GpuFence = GpuHandle<SDL_GPUFence, SDL_ReleaseGPUFence>;

} // namespace dorian::render
