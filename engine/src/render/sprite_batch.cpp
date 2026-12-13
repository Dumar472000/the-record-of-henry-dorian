#include "dorian/render/sprite_batch.hpp"

#include <algorithm>
#include <cmath>

namespace dorian::render {

ViewportRect compute_integer_viewport(int window_w,
                                      int window_h,
                                      int internal_w,
                                      int internal_h) noexcept {
    if (window_w <= 0 || window_h <= 0 || internal_w <= 0 || internal_h <= 0) {
        return ViewportRect{0, 0, internal_w, internal_h, 1};
    }

    const int scale_x = window_w / internal_w;
    const int scale_y = window_h / internal_h;
    const int scale = std::min(scale_x, scale_y);

    if (scale >= 1) {
        const int vp_w = internal_w * scale;
        const int vp_h = internal_h * scale;
        return ViewportRect{
            (window_w - vp_w) / 2,
            (window_h - vp_h) / 2,
            vp_w,
            vp_h,
            scale,
        };
    }

    // Fallback when window is smaller than 480x270: preserve exact 16:9 aspect ratio
    const float sx = static_cast<float>(window_w) / static_cast<float>(internal_w);
    const float sy = static_cast<float>(window_h) / static_cast<float>(internal_h);
    const float s = std::min(sx, sy);
    const int vp_w = std::max(1, static_cast<int>(std::floor(static_cast<float>(internal_w) * s)));
    const int vp_h = std::max(1, static_cast<int>(std::floor(static_cast<float>(internal_h) * s)));
    return ViewportRect{
        (window_w - vp_w) / 2,
        (window_h - vp_h) / 2,
        vp_w,
        vp_h,
        1,
    };
}

void SpriteBatchQueue::reserve(std::size_t max_sprites) {
    // Reserve extra room for optional contact shadow quads
    const std::size_t capacity_quads = max_sprites * 2U;
    items_.reserve(capacity_quads);
    vertices_.reserve(capacity_quads * 4U);
    indices_.reserve(capacity_quads * 6U);
}

void SpriteBatchQueue::clear() noexcept {
    items_.clear();
    vertices_.clear();
    indices_.clear();
    world_span_ = {};
    crayon_span_ = {};
    weather_span_ = {};
    ui_span_ = {};
}

void SpriteBatchQueue::push(const SpriteDrawCommand& cmd) {
    const auto order = static_cast<std::uint32_t>(items_.size());
    items_.push_back(SortItem{
        static_cast<std::uint8_t>(cmd.layer),
        cmd.world_pos.y - cmd.sort_y_offset,
        cmd.world_pos.z,
        order,
        cmd,
    });

    if ((cmd.flags & SpriteFlags::CastContactShadow) != 0U && cmd.shadow_radius_x > 0.0f &&
        cmd.shadow_radius_y > 0.0f) {
        // Alpine Blue-Gray (#4A5D7A) at 40% alpha per ART_BIBLE.md (never #000000)
        SpriteDrawCommand shadow{};
        shadow.world_pos = cmd.world_pos;
        shadow.region = assets::SpriteRegion{
            static_cast<int>(std::round(cmd.shadow_radius_x * 2.0f)),
            static_cast<int>(std::round(cmd.shadow_radius_y * 2.0f)),
            0.0f,
            0.0f,
            1.0f,
            1.0f,
        };
        shadow.anchor_x = 0.5f;
        shadow.anchor_y = 0.5f;
        shadow.tint = ColorRGBA{74.0f / 255.0f, 93.0f / 255.0f, 122.0f / 255.0f, 0.42f};
        shadow.layer = RenderLayer::ContactShadow;
        shadow.effect_tag = kEffectContactShadow;

        items_.push_back(SortItem{
            static_cast<std::uint8_t>(RenderLayer::ContactShadow),
            cmd.world_pos.y,
            cmd.world_pos.z,
            order,
            shadow,
        });
    }
}

void SpriteBatchQueue::emit_quad(const SpriteDrawCommand& cmd, float cam_x, float cam_y) noexcept {
    const math::Vec2 screen = math::project_oblique(cmd.world_pos);
    const float w =
        cmd.custom_width > 0.0f ? std::round(cmd.custom_width) : static_cast<float>(cmd.region.width);
    const float h = cmd.custom_height > 0.0f ? std::round(cmd.custom_height)
                                             : static_cast<float>(cmd.region.height);

    // Snap top-left to exact integer pixel on 480x270 canvas (zero mixels!)
    const float left = std::floor(screen.x - cam_x - w * cmd.anchor_x + 0.5f);
    const float top = std::floor(screen.y - cam_y - h * cmd.anchor_y + 0.5f);
    const float right = left + w;
    const float bottom = top + h;

    float u0 = cmd.region.u0;
    float u1 = cmd.region.u1;
    if ((cmd.flags & SpriteFlags::FlipX) != 0U) {
        std::swap(u0, u1);
    }
    const float v0 = cmd.region.v0;
    const float v1 = cmd.region.v1;

    const auto base_vertex = static_cast<std::uint32_t>(vertices_.size());
    const ColorRGBA& c = cmd.tint;

    vertices_.push_back(SpriteVertex{left, top, u0, v0, c.r, c.g, c.b, c.a, cmd.effect_tag});
    vertices_.push_back(SpriteVertex{right, top, u1, v0, c.r, c.g, c.b, c.a, cmd.effect_tag});
    vertices_.push_back(SpriteVertex{right, bottom, u1, v1, c.r, c.g, c.b, c.a, cmd.effect_tag});
    vertices_.push_back(SpriteVertex{left, bottom, u0, v1, c.r, c.g, c.b, c.a, cmd.effect_tag});

    indices_.push_back(base_vertex + 0U);
    indices_.push_back(base_vertex + 1U);
    indices_.push_back(base_vertex + 2U);
    indices_.push_back(base_vertex + 0U);
    indices_.push_back(base_vertex + 2U);
    indices_.push_back(base_vertex + 3U);
}

void SpriteBatchQueue::build(math::Vec2 camera_pos) noexcept {
    vertices_.clear();
    indices_.clear();
    world_span_ = {};
    crayon_span_ = {};
    weather_span_ = {};
    ui_span_ = {};

    std::sort(items_.begin(), items_.end(), [](const SortItem& a, const SortItem& b) {
        if (a.layer != b.layer) {
            return a.layer < b.layer;
        }
        // UI elements strictly preserve submission order (shadow -> fill -> border -> text)
        if (a.layer == static_cast<std::uint8_t>(RenderLayer::Ui)) {
            return a.order < b.order;
        }
        // Terrain tiles sort by elevation ascending first so higher ledges cleanly overlap lower snow
        if (a.layer == static_cast<std::uint8_t>(RenderLayer::TerrainGround)) {
            if (a.sort_z != b.sort_z) {
                return a.sort_z < b.sort_z;
            }
            if (a.sort_y != b.sort_y) {
                return a.sort_y < b.sort_y;
            }
            return a.order < b.order;
        }
        if (a.sort_y != b.sort_y) {
            return a.sort_y < b.sort_y;
        }
        if (a.sort_z != b.sort_z) {
            return a.sort_z < b.sort_z;
        }
        return a.order < b.order;
    });

    const float cam_x = std::floor(camera_pos.x + 0.5f);
    const float cam_y = std::floor(camera_pos.y + 0.5f);

    // Emit World span (TerrainGround + ContactShadow + World)
    world_span_.first_index = 0U;
    for (const auto& item : items_) {
        if (item.layer <= static_cast<std::uint8_t>(RenderLayer::World)) {
            emit_quad(item.cmd, cam_x, cam_y);
        }
    }
    world_span_.index_count = static_cast<std::uint32_t>(indices_.size()) - world_span_.first_index;

    // Emit CrayonEmissive span (Pass 2 boiling pastel/crayon layer)
    crayon_span_.first_index = static_cast<std::uint32_t>(indices_.size());
    for (const auto& item : items_) {
        if (item.layer == static_cast<std::uint8_t>(RenderLayer::CrayonEmissive)) {
            emit_quad(item.cmd, cam_x, cam_y);
        }
    }
    crayon_span_.index_count =
        static_cast<std::uint32_t>(indices_.size()) - crayon_span_.first_index;

    // Emit Weather span (falling snow drawn over world)
    weather_span_.first_index = static_cast<std::uint32_t>(indices_.size());
    for (const auto& item : items_) {
        if (item.layer == static_cast<std::uint8_t>(RenderLayer::Weather)) {
            emit_quad(item.cmd, cam_x, cam_y);
        }
    }
    weather_span_.index_count =
        static_cast<std::uint32_t>(indices_.size()) - weather_span_.first_index;

    // Emit Ui span in screen-pixel space (camera-independent crisp 480x270 overlay)
    ui_span_.first_index = static_cast<std::uint32_t>(indices_.size());
    for (const auto& item : items_) {
        if (item.layer == static_cast<std::uint8_t>(RenderLayer::Ui)) {
            emit_quad(item.cmd, 0.0f, 0.0f);
        }
    }
    ui_span_.index_count = static_cast<std::uint32_t>(indices_.size()) - ui_span_.first_index;
}

} // namespace dorian::render
