#pragma once

#include "dorian/assets/sprite_atlas.hpp"
#include "dorian/math/vec.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace dorian::render {

inline constexpr int kInternalWidth = 480;
inline constexpr int kInternalHeight = 270;
inline constexpr int kOverscanPad = 1;
inline constexpr int kWorldTargetWidth = kInternalWidth + kOverscanPad * 2;
inline constexpr int kWorldTargetHeight = kInternalHeight + kOverscanPad * 2;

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
    void push_ui_rect(float x, float y, float w, float h, ColorRGBA color) noexcept;

    /// Sorts dynamic world sprites and emits crisp integer-snapped quads in O(N) per layer.
    /// Optional `world_offset` (e.g. {1, 1} for 482x272 overscan) shifts world-space quads only.
    void build(math::Vec2 camera_pos, math::Vec2 world_offset = {}) noexcept;

    [[nodiscard]] const std::vector<SpriteVertex>& vertices() const noexcept { return vertices_; }
    [[nodiscard]] const std::vector<std::uint32_t>& indices() const noexcept { return indices_; }
    [[nodiscard]] BatchSpan world_span() const noexcept { return world_span_; }
    [[nodiscard]] BatchSpan crayon_span() const noexcept { return crayon_span_; }
    [[nodiscard]] BatchSpan weather_span() const noexcept { return weather_span_; }
    [[nodiscard]] BatchSpan ui_span() const noexcept { return ui_span_; }

private:
    static constexpr std::size_t kTerrainBuckets = 8U;

    struct WorldSortItem {
        float sort_y{0.0f};
        float sort_z{0.0f};
        std::uint32_t order{0};
        SpriteDrawCommand cmd{};
    };

    struct UiRectCommand {
        float x{0.0f};
        float y{0.0f};
        float w{0.0f};
        float h{0.0f};
        ColorRGBA tint{};
    };

    std::array<std::vector<SpriteDrawCommand>, kTerrainBuckets> terrain_buckets_{};
    std::vector<SpriteDrawCommand> shadow_items_;
    std::vector<WorldSortItem> world_items_;
    std::vector<SpriteDrawCommand> crayon_items_;
    std::vector<SpriteDrawCommand> weather_items_;
    std::vector<SpriteDrawCommand> ui_items_;
    std::vector<UiRectCommand> ui_rects_;
    std::uint32_t next_order_{0U};

    std::vector<SpriteVertex> vertices_;
    std::vector<std::uint32_t> indices_;
    BatchSpan world_span_{};
    BatchSpan crayon_span_{};
    BatchSpan weather_span_{};
    BatchSpan ui_span_{};
};

} // namespace dorian::render
