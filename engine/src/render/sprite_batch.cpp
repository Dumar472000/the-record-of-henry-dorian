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
    const std::size_t capacity_quads = max_sprites * 2U;
    for (auto& bucket : terrain_buckets_) {
        bucket.reserve(max_sprites / 2U + 64U);
    }
    shadow_items_.reserve(256U);
    world_items_.reserve(256U);
    crayon_items_.reserve(128U);
    weather_items_.reserve(256U);
    ui_items_.reserve(64U);
    ui_rects_.reserve(max_sprites);
    vertices_.reserve(capacity_quads * 4U);
    indices_.reserve(capacity_quads * 6U);
}

void SpriteBatchQueue::clear() noexcept {
    for (auto& bucket : terrain_buckets_) {
        bucket.clear();
    }
    shadow_items_.clear();
    world_items_.clear();
    crayon_items_.clear();
    weather_items_.clear();
    ui_items_.clear();
    ui_rects_.clear();
    next_order_ = 0U;

    vertices_.clear();
    indices_.clear();
    world_span_ = {};
    crayon_span_ = {};
    weather_span_ = {};
    ui_span_ = {};
}

void SpriteBatchQueue::push_ui_rect(float x, float y, float w, float h, ColorRGBA color) noexcept {
    ui_rects_.push_back(UiRectCommand{x, y, w, h, color});
}

void SpriteBatchQueue::push(const SpriteDrawCommand& cmd) {
    const std::uint32_t order = next_order_++;
    switch (cmd.layer) {
        case RenderLayer::TerrainGround: {
            const int bucket_idx =
                std::clamp(static_cast<int>(std::round(cmd.world_pos.z / 12.0f)),
                           0,
                           static_cast<int>(kTerrainBuckets - 1U));
            terrain_buckets_[static_cast<std::size_t>(bucket_idx)].push_back(cmd);
            break;
        }
        case RenderLayer::ContactShadow:
            shadow_items_.push_back(cmd);
            break;
        case RenderLayer::World:
            world_items_.push_back(WorldSortItem{
                cmd.world_pos.y - cmd.sort_y_offset,
                cmd.world_pos.z,
                order,
                cmd,
            });
            break;
        case RenderLayer::CrayonEmissive:
            crayon_items_.push_back(cmd);
            break;
        case RenderLayer::Weather:
            weather_items_.push_back(cmd);
            break;
        case RenderLayer::Ui:
            ui_items_.push_back(cmd);
            break;
    }

    if ((cmd.flags & SpriteFlags::CastContactShadow) != 0U && cmd.shadow_radius_x > 0.0f &&
        cmd.shadow_radius_y > 0.0f) {
        // Alpine Blue-Gray (#4A5D7A) at 42% alpha per ART_BIBLE.md (never #000000)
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
        shadow_items_.push_back(shadow);
    }
}

namespace {

inline void write_sprite_quad(const SpriteDrawCommand& cmd,
                              float cam_x,
                              float cam_y,
                              float snap_scale,
                              float inv_snap_scale,
                              SpriteVertex*& v_out,
                              std::uint32_t*& i_out,
                              std::uint32_t& base_vertex) noexcept {
    const float sx = cmd.world_pos.x;
    const float sy = cmd.world_pos.y - cmd.world_pos.z;
    const float w =
        cmd.custom_width > 0.0f ? std::round(cmd.custom_width) : static_cast<float>(cmd.region.width);
    const float h = cmd.custom_height > 0.0f ? std::round(cmd.custom_height)
                                             : static_cast<float>(cmd.region.height);

    // Snap top-left to exact viewport-scale pixel (zero mixels, zero moving-sprite sawtooth jitter!)
    const float left = std::floor((sx - cam_x - w * cmd.anchor_x) * snap_scale + 0.5f) * inv_snap_scale;
    const float top = std::floor((sy - cam_y - h * cmd.anchor_y) * snap_scale + 0.5f) * inv_snap_scale;
    const float right = left + w;
    const float bottom = top + h;

    float u0 = cmd.region.u0;
    float u1 = cmd.region.u1;
    if ((cmd.flags & SpriteFlags::FlipX) != 0U) {
        const float tmp = u0;
        u0 = u1;
        u1 = tmp;
    }
    const float v0 = cmd.region.v0;
    const float v1 = cmd.region.v1;

    const ColorRGBA& c = cmd.tint;
    const float tag = cmd.effect_tag;
    v_out[0] = SpriteVertex{left, top, u0, v0, c.r, c.g, c.b, c.a, tag};
    v_out[1] = SpriteVertex{right, top, u1, v0, c.r, c.g, c.b, c.a, tag};
    v_out[2] = SpriteVertex{right, bottom, u1, v1, c.r, c.g, c.b, c.a, tag};
    v_out[3] = SpriteVertex{left, bottom, u0, v1, c.r, c.g, c.b, c.a, tag};
    v_out += 4;

    const std::uint32_t bv = base_vertex;
    i_out[0] = bv + 0U;
    i_out[1] = bv + 1U;
    i_out[2] = bv + 2U;
    i_out[3] = bv + 0U;
    i_out[4] = bv + 2U;
    i_out[5] = bv + 3U;
    i_out += 6;
    base_vertex = bv + 4U;
}

} // namespace

void SpriteBatchQueue::build(math::Vec2 camera_pos, float snap_scale) noexcept {
    world_span_ = {};
    crayon_span_ = {};
    weather_span_ = {};
    ui_span_ = {};

    // Pre-compute exact vertex & index counts so we write straight through raw pointers
    // (zero per-vertex push_back overhead, zero heap reallocation when reserved!)
    std::size_t world_quads = shadow_items_.size() + world_items_.size();
    for (const auto& bucket : terrain_buckets_) {
        world_quads += bucket.size();
    }
    const std::size_t crayon_quads = crayon_items_.size();
    const std::size_t weather_quads = weather_items_.size();
    const std::size_t ui_quads = ui_items_.size() + ui_rects_.size();
    const std::size_t total_quads = world_quads + crayon_quads + weather_quads + ui_quads;

    vertices_.resize(total_quads * 4U);
    indices_.resize(total_quads * 6U);
    if (total_quads == 0U) {
        return;
    }

    // Sort ONLY the small dynamic World entity list (~30-60 items); Terrain, Shadows,
    // Crayon, Weather, and UI are emitted in exact O(N) bucketed submission order!
    std::sort(world_items_.begin(), world_items_.end(), [](const WorldSortItem& a, const WorldSortItem& b) {
        if (a.sort_y != b.sort_y) {
            return a.sort_y < b.sort_y;
        }
        if (a.sort_z != b.sort_z) {
            return a.sort_z < b.sort_z;
        }
        return a.order < b.order;
    });

    const float s = (snap_scale >= 1.0f) ? snap_scale : 1.0f;
    const float inv_s = 1.0f / s;
    // Snap terrain camera once so adjacent integer-placed tiles share exact bit-identical seams;
    // keep exact continuous camera_pos for World/Shadow/Crayon/Weather so moving characters
    // tracking the camera have literally ZERO sawtooth jitter (0.0px variance)!
    const float terrain_cam_x = std::floor(camera_pos.x * s + 0.5f) * inv_s;
    const float terrain_cam_y = std::floor(camera_pos.y * s + 0.5f) * inv_s;
    const float cam_x = camera_pos.x;
    const float cam_y = camera_pos.y;

    SpriteVertex* v_out = vertices_.data();
    std::uint32_t* i_out = indices_.data();
    std::uint32_t base_vertex = 0U;

    // 1. World span (TerrainGround ascending by elevation -> ContactShadow -> sorted World)
    world_span_.first_index = 0U;
    world_span_.index_count = static_cast<std::uint32_t>(world_quads * 6U);
    for (const auto& bucket : terrain_buckets_) {
        const SpriteDrawCommand* data = bucket.data();
        const std::size_t n = bucket.size();
        for (std::size_t k = 0; k < n; ++k) {
            write_sprite_quad(
                data[k], terrain_cam_x, terrain_cam_y, s, inv_s, v_out, i_out, base_vertex);
        }
    }
    for (const SpriteDrawCommand& cmd : shadow_items_) {
        write_sprite_quad(cmd, cam_x, cam_y, s, inv_s, v_out, i_out, base_vertex);
    }
    for (const WorldSortItem& item : world_items_) {
        write_sprite_quad(item.cmd, cam_x, cam_y, s, inv_s, v_out, i_out, base_vertex);
    }

    // 2. CrayonEmissive span (Pass 2 boiling pastel/crayon layer)
    crayon_span_.first_index = world_span_.first_index + world_span_.index_count;
    crayon_span_.index_count = static_cast<std::uint32_t>(crayon_quads * 6U);
    for (const SpriteDrawCommand& cmd : crayon_items_) {
        write_sprite_quad(cmd, cam_x, cam_y, s, inv_s, v_out, i_out, base_vertex);
    }

    // 3. Weather span (falling snow, drifting mist motes, rising embers)
    weather_span_.first_index = crayon_span_.first_index + crayon_span_.index_count;
    weather_span_.index_count = static_cast<std::uint32_t>(weather_quads * 6U);
    for (const SpriteDrawCommand& cmd : weather_items_) {
        write_sprite_quad(cmd, cam_x, cam_y, s, inv_s, v_out, i_out, base_vertex);
    }

    // 4. Ui span on the crisp 480x270 integer grid
    ui_span_.first_index = weather_span_.first_index + weather_span_.index_count;
    ui_span_.index_count = static_cast<std::uint32_t>(ui_quads * 6U);
    for (const SpriteDrawCommand& cmd : ui_items_) {
        write_sprite_quad(cmd, 0.0f, 0.0f, 1.0f, 1.0f, v_out, i_out, base_vertex);
    }
    const UiRectCommand* rects = ui_rects_.data();
    const std::size_t rect_count = ui_rects_.size();
    for (std::size_t k = 0; k < rect_count; ++k) {
        const UiRectCommand& r = rects[k];
        const float left = std::floor(r.x + 0.5f);
        const float top = std::floor(r.y + 0.5f);
        const float right = left + std::round(r.w);
        const float bottom = top + std::round(r.h);
        const ColorRGBA& c = r.tint;
        v_out[0] = SpriteVertex{left, top, 0.0f, 0.0f, c.r, c.g, c.b, c.a, kEffectSolidTint};
        v_out[1] = SpriteVertex{right, top, 1.0f, 0.0f, c.r, c.g, c.b, c.a, kEffectSolidTint};
        v_out[2] = SpriteVertex{right, bottom, 1.0f, 1.0f, c.r, c.g, c.b, c.a, kEffectSolidTint};
        v_out[3] = SpriteVertex{left, bottom, 0.0f, 1.0f, c.r, c.g, c.b, c.a, kEffectSolidTint};
        v_out += 4;

        const std::uint32_t bv = base_vertex;
        i_out[0] = bv + 0U;
        i_out[1] = bv + 1U;
        i_out[2] = bv + 2U;
        i_out[3] = bv + 0U;
        i_out[4] = bv + 2U;
        i_out[5] = bv + 3U;
        i_out += 6;
        base_vertex = bv + 4U;
    }
}

} // namespace dorian::render
