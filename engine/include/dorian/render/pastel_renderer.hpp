#pragma once

#include "dorian/math/vec.hpp"
#include "dorian/render/gpu_context.hpp"
#include "dorian/render/gpu_resources.hpp"
#include "dorian/render/shader_compiler.hpp"
#include "dorian/render/sprite_batch.hpp"

#include <cstdint>
#include <filesystem>
#include <functional>
#include <optional>
#include <string>
#include <string_view>

namespace dorian::render {

enum class ActPalette : std::uint8_t {
    PrologueMonet = 0,
    Act1WhiteExpanse = 1,
    Act23DhurwinPastel = 2,
    Act5EpilogueDawn = 3,
};

struct PastelAssetPaths {
    std::filesystem::path sprite_atlas_png;
    std::filesystem::path watercolor_sky_png;
    std::filesystem::path paper_albedo_png;
    std::filesystem::path paper_tooth_png;
    std::filesystem::path journal_spread_png; // Optional: open sketchbook UI background
};

struct FrameParams {
    float time_sec{0.0f};
    math::Vec2 camera_pos{};

    // Diegetic Pass 2 campfire & Dhurwin positions on the 480x270 internal canvas
    math::Vec2 fire_screen_px{240.0f, 150.0f};
    float fire_radius_px{88.0f};
    float fire_intensity{1.0f};

    math::Vec2 dhurwin_screen_px{282.0f, 138.0f};
    float dhurwin_radius_px{34.0f};
    float call_dhurwin_pulse{0.0f};

    ActPalette palette{ActPalette::Act23DhurwinPastel};
    float paper_opacity{0.14f};       // ART_BIBLE: 10-18%
    float crayon_jitter_scale{1.0f};  // Accessibility reduced-motion toggle (0..1)
    float warmth{80.0f};              // 0..100 (frost crystals appear < 35)
    float dread{10.0f};               // 0..100 (charcoal tremor appears > 50)
    bool journal_open{false};
    float collapse_fade{0.0f};        // 0..1 soft watercolor fade-to-cream on collapse
};

using DebugOverlayFn =
    std::function<void(SDL_GPUCommandBuffer*, SDL_GPUTexture*, Uint32, Uint32)>;

/// 5-Pass "Tactile Pixel-Pastel" SDL_GPU Renderer with F5 HLSL hot-reload and offscreen PNG export.
class PastelRenderer {
public:
    static constexpr std::uint32_t kMaxBatchSprites = 8192U;
    static constexpr int kMaxRenderScale = 4;

    [[nodiscard]] static std::optional<PastelRenderer> create(const GpuContext& gpu,
                                                              const PastelAssetPaths& assets,
                                                              std::string& out_error);

    ~PastelRenderer() = default;
    PastelRenderer(const PastelRenderer&) = delete;
    PastelRenderer& operator=(const PastelRenderer&) = delete;
    PastelRenderer(PastelRenderer&&) noexcept = default;
    PastelRenderer& operator=(PastelRenderer&&) noexcept = default;

    /// Recompiles all HLSL passes via DXC and atomically swaps pipelines on success.
    bool reload_shaders(std::string& out_error);

    /// Loads and atomically swaps the active sprite atlas and Monet watercolor sky textures.
    bool set_scene_textures(const std::filesystem::path& sprite_atlas_png,
                            const std::filesystem::path& watercolor_sky_png,
                            std::string& out_error);

    /// Syncs offscreen world render targets to the window's integer viewport scale (1x..4x)
    /// and returns that scale so SpriteBatchQueue snaps sprites cleanly to native monitor pixels.
    [[nodiscard]] int sync_target_scale() noexcept;
    [[nodiscard]] int target_scale() const noexcept { return target_scale_; }

    /// Renders all 5 passes and presents integer-scaled to the window swapchain.
    /// Optional debug_overlay runs after Pass 4 (Debug-only Dear ImGui live tuner).
    bool render_to_swapchain(const SpriteBatchQueue& batch,
                             const FrameParams& params,
                             const DebugOverlayFn& debug_overlay = {}) noexcept;

    [[nodiscard]] SDL_GPUTextureFormat swapchain_format() const noexcept {
        return swapchain_format_;
    }

    /// Renders all 5 passes into an offscreen RGBA8 texture (480*scale x 270*scale) and saves PNG.
    bool capture_to_png(const SpriteBatchQueue& batch,
                        const FrameParams& params,
                        std::string_view out_path,
                        int scale,
                        std::string& out_error);

private:
    struct PipelineSet {
        GpuGraphicsPipeline sky;
        GpuGraphicsPipeline world_sprites;
        GpuGraphicsPipeline crayon_sprites;
        GpuGraphicsPipeline crayon_composite;
        GpuGraphicsPipeline palette_grade;
        GpuGraphicsPipeline texture_blit;
        GpuGraphicsPipeline paper_present;
        GpuGraphicsPipeline paper_capture;
        GpuGraphicsPipeline ui_present;
        GpuGraphicsPipeline ui_capture;
    };

    PastelRenderer() = default;

    bool build_pipelines(bool force_recompile, PipelineSet& out_set, std::string& out_error);
    bool ensure_target_scale(int desired_scale, std::string& out_error);
    void encode_scene_passes(SDL_GPUCommandBuffer* cmd,
                             const SpriteBatchQueue& batch,
                             const FrameParams& params) noexcept;
    void encode_paper_pass(SDL_GPUCommandBuffer* cmd,
                           SDL_GPUTexture* target,
                           SDL_GPUGraphicsPipeline* pipeline,
                           SDL_GPUGraphicsPipeline* ui_pipeline,
                           const SpriteBatchQueue& batch,
                           const ViewportRect& viewport,
                           bool clear_letterbox,
                           const FrameParams& params) noexcept;

    SDL_GPUDevice* device_{nullptr};
    SDL_Window* window_{nullptr};
    SDL_GPUTextureFormat swapchain_format_{SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM};
    ShaderPaths shader_paths_{};

    // Offscreen render targets (960x540 smooth watercolor sky + 480*S x 270*S crisp pixel world)
    int target_scale_{0};
    GpuTexture sky_target_;
    GpuTexture world_target_;
    GpuTexture crayon_target_;
    GpuTexture crayon_comp_target_;
    GpuTexture graded_target_;

    // Loaded art assets
    GpuTexture atlas_tex_;
    GpuTexture sky_tex_;
    GpuTexture paper_albedo_tex_;
    GpuTexture paper_tooth_tex_;
    GpuTexture journal_spread_tex_;

    // Samplers
    GpuSampler point_clamp_;
    GpuSampler linear_clamp_;
    GpuSampler linear_wrap_;

    // Pre-allocated zero-alloc sprite batch GPU buffers
    GpuBuffer vertex_buffer_;
    GpuBuffer index_buffer_;
    GpuTransferBuffer upload_transfer_;
    std::uint32_t max_vertex_bytes_{0};
    std::uint32_t max_index_bytes_{0};

    PipelineSet pipelines_;
};

} // namespace dorian::render
