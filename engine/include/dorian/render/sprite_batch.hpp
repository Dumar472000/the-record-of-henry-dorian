#pragma once

#include "dorian/assets/sprite_atlas.hpp"
#include "dorian/math/vec.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace dorian::render {

inline constexpr int kInternalWidth = 480;
inline constexpr int kInternalHeight = 270;

inline constexpr float kEffectCrispPixel = 0.0f;
inline constexpr float kEffectCrayon = 1.0f;
inline constexpr float kEffectContactShadow = 2.0f;
inline constexpr float kEffectSolidTint = 3.0f;

struct ColorRGBA {
    float r{1.0f};
    float g{1.0f};
    float b{1.0f};
    float a{1.0f};
};

enum class RenderLayer : std::uint8_t {
    TerrainGround = 0,
    ContactShadow = 1,
    World = 2,
    CrayonEmissive = 3,
    Weather = 4,
    Ui = 5,
};

namespace SpriteFlags {
inline constexpr std::uint8_t None = 0U;
inline constexpr std::uint8_t FlipX = 1U << 0U;
inline constexpr std::uint8_t CastContactShadow = 1U << 1U;
} // namespace SpriteFlags

struct SpriteDrawCommand {
    math::Vec3 world_pos{};
    float sort_y_offset{0.0f};
    assets::SpriteRegion region{};
    float anchor_x{0.5f};
    float anchor_y{1.0f};
    ColorRGBA tint{};
    RenderLayer layer{RenderLayer::World};
    std::uint8_t flags{SpriteFlags::None};
    float effect_tag{kEffectCrispPixel};
    float shadow_radius_x{0.0f};
    float shadow_radius_y{0.0f};
    float custom_width{0.0f};  // 0 = use region.width
    float custom_height{0.0f}; // 0 = use region.height
};

/// Tightly packed vertex emitted on the 480x270 integer pixel grid.
struct SpriteVertex {
    float x{0.0f};
    float y{0.0f};
    float u{0.0f};
    float v{0.0f};
    float r{1.0f};
    float g{1.0f};
    float b{1.0f};
    float a{1.0f};
    float effect_tag{0.0f};
};

struct BatchSpan {
    std::uint32_t first_index{0};
    std::uint32_t index_count{0};
};

struct ViewportRect {
    int x{0};
    int y{0};
    int width{kInternalWidth};
    int height{kInternalHeight};
    int scale{1};
};

/// Computes the largest clean integer-scaled centered viewport (zero mixels).
[[nodiscard]] ViewportRect compute_integer_viewport(int window_w,
                                                    int window_h,
                                                    int internal_w = kInternalWidth,
                                                    int internal_h = kInternalHeight) noexcept;

/// Zero-allocation oblique sprite batcher with painter sorting and pixel-grid snapping.
class SpriteBatchQueue {
public:
    void reserve(std::size_t max_sprites);
    void clear() noexcept;
    void push(const SpriteDrawCommand& cmd);

    /// Sorts queued sprites and emits crisp integer-snapped quads for World and Crayon passes.
    void build(math::Vec2 camera_pos) noexcept;

    [[nodiscard]] const std::vector<SpriteVertex>& vertices() const noexcept { return vertices_; }
    [[nodiscard]] const std::vector<std::uint32_t>& indices() const noexcept { return indices_; }
    [[nodiscard]] BatchSpan world_span() const noexcept { return world_span_; }
    [[nodiscard]] BatchSpan crayon_span() const noexcept { return crayon_span_; }
    [[nodiscard]] BatchSpan weather_span() const noexcept { return weather_span_; }
    [[nodiscard]] BatchSpan ui_span() const noexcept { return ui_span_; }

private:
    struct SortItem {
        std::uint8_t layer{0};
        float sort_y{0.0f};
        float sort_z{0.0f};
        std::uint32_t order{0};
        SpriteDrawCommand cmd{};
    };

    void emit_quad(const SpriteDrawCommand& cmd, float cam_x, float cam_y) noexcept;

    std::vector<SortItem> items_;
    std::vector<SpriteVertex> vertices_;
    std::vector<std::uint32_t> indices_;
    BatchSpan world_span_{};
    BatchSpan crayon_span_{};
    BatchSpan weather_span_{};
    BatchSpan ui_span_{};
};

} // namespace dorian::render
