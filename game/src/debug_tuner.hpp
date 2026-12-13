#pragma once

#include "dorian/gameplay/scene_manager.hpp"
#include "dorian/render/gpu_context.hpp"
#include "dorian/render/pastel_renderer.hpp"

#include <SDL3/SDL.h>

#include <optional>

namespace dorian::game {

/// Debug-only Dear ImGui live survival/shader/scene tuner toggled with F1 (compiled out in Release).
class DebugTuner {
public:
    DebugTuner() = default;
    ~DebugTuner();

    DebugTuner(const DebugTuner&) = delete;
    DebugTuner& operator=(const DebugTuner&) = delete;

    bool init(const render::GpuContext& gpu, SDL_GPUTextureFormat swapchain_format);
    void shutdown() noexcept;

    void process_event(const SDL_Event& ev) noexcept;
    void toggle() noexcept { visible_ = !visible_; }
    [[nodiscard]] bool visible() const noexcept { return visible_; }
    [[nodiscard]] bool wants_keyboard() const noexcept;

    void render_overlay(SDL_GPUCommandBuffer* cmd,
                        SDL_GPUTexture* swapchain_tex,
                        gameplay::SceneManager& scene_mgr,
                        render::FrameParams& frame_params,
                        float& master_volume,
                        bool& out_reload_shaders_requested,
                        bool& out_reset_requested,
                        std::optional<gameplay::SceneId>& out_jump_scene_requested) noexcept;

private:
    SDL_GPUDevice* device_{nullptr};
    bool initialized_{false};
    bool visible_{false};
};

} // namespace dorian::game
