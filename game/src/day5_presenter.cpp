#include "day5_presenter.hpp"

#include "dorian/render/pixel_ui.hpp"

#include <algorithm>
#include <cmath>
#include <string_view>

namespace dorian::game {

namespace {

bool req_sprite(const assets::SpriteAtlas& atlas,
                std::string_view name,
                assets::SpriteId& out_id,
                std::string& out_error) {
    out_id = atlas.find(name);
    if (out_id == assets::kInvalidSprite) {
        out_error = "Day5Presenter missing sprite: " + std::string(name);
        return false;
    }
    return true;
}

} // namespace

void Day5Presenter::respawn_ember(Ember& e, math::Vec3 fire_pos) noexcept {
    e.x = fire_pos.x + rng_.range_float(-7.0f, 7.0f);
    e.y = fire_pos.y - fire_pos.z - 8.0f + rng_.range_float(-4.0f, 2.0f);
    e.max_life = rng_.range_float(0.8f, 1.9f);
    e.life = rng_.range_float(0.0f, e.max_life);
    e.drift = rng_.range_float(-8.0f, 8.0f);
}

bool Day5Presenter::init(const assets::SpriteAtlas& atlas, std::string& out_error) {
    if (!req_sprite(atlas, "henry_idle_0", ids_.henry_idle_0, out_error)) return false;
    if (!req_sprite(atlas, "henry_walk_0", ids_.henry_walk_0, out_error)) return false;
    if (!req_sprite(atlas, "henry_walk_1", ids_.henry_walk_1, out_error)) return false;
    if (!req_sprite(atlas, "henry_climb", ids_.henry_climb, out_error)) return false;
    if (!req_sprite(atlas, "henry_shiver", ids_.henry_shiver, out_error)) return false;
    if (!req_sprite(atlas, "henry_flint", ids_.henry_flint, out_error)) return false;

    if (!req_sprite(atlas, "dhurwin_idle", ids_.dhurwin_idle, out_error)) return false;
    if (!req_sprite(atlas, "dhurwin_walk", ids_.dhurwin_walk, out_error)) return false;
    if (!req_sprite(atlas, "dhurwin_point", ids_.dhurwin_point, out_error)) return false;
    if (!req_sprite(atlas, "dhurwin_sit", ids_.dhurwin_sit, out_error)) return false;

    if (!req_sprite(atlas, "pine_tall", ids_.pine_tall, out_error)) return false;
    if (!req_sprite(atlas, "pine_small", ids_.pine_small, out_error)) return false;
    if (!req_sprite(atlas, "spruce_windbreak", ids_.spruce_windbreak, out_error)) return false;
    if (!req_sprite(atlas, "log_bridge", ids_.log_bridge, out_error)) return false;
    if (!req_sprite(atlas, "birch_bark", ids_.birch_bark, out_error)) return false;
    if (!req_sprite(atlas, "deadfall_twigs", ids_.deadfall_twigs, out_error)) return false;
    if (!req_sprite(atlas, "firepit_unlit", ids_.firepit_unlit, out_error)) return false;
    if (!req_sprite(atlas, "firepit_lit_0", ids_.firepit_lit_0, out_error)) return false;
    if (!req_sprite(atlas, "firepit_lit_1", ids_.firepit_lit_1, out_error)) return false;
    if (!req_sprite(atlas, "cairn_hint", ids_.cairn_hint, out_error)) return false;
    if (!req_sprite(atlas, "stump_hint", ids_.stump_hint, out_error)) return false;
    if (!req_sprite(atlas, "raven_perched", ids_.raven_perched, out_error)) return false;

    if (!req_sprite(atlas, "snow_top_0", ids_.snow_top_0, out_error)) return false;
    if (!req_sprite(atlas, "snow_top_1", ids_.snow_top_1, out_error)) return false;
    if (!req_sprite(atlas, "snow_edge_n_0", ids_.snow_edge_n_0, out_error)) return false;
    if (!req_sprite(atlas, "snow_edge_n_1", ids_.snow_edge_n_1, out_error)) return false;
    if (!req_sprite(atlas, "snow_edge_e_0", ids_.snow_edge_e_0, out_error)) return false;
    if (!req_sprite(atlas, "snow_edge_e_1", ids_.snow_edge_e_1, out_error)) return false;
    if (!req_sprite(atlas, "cliff_face_0", ids_.cliff_face[0], out_error)) return false;
    if (!req_sprite(atlas, "cliff_face_1", ids_.cliff_face[1], out_error)) return false;
    if (!req_sprite(atlas, "cliff_face_2", ids_.cliff_face[2], out_error)) return false;
    if (!req_sprite(atlas, "cliff_east_end", ids_.cliff_east_end, out_error)) return false;
    if (!req_sprite(atlas, "stone_steps", ids_.stone_steps, out_error)) return false;
    if (!req_sprite(atlas, "boulder_snow", ids_.boulder_snow, out_error)) return false;
    if (!req_sprite(atlas, "grass_tuft", ids_.grass_tuft, out_error)) return false;
    if (!req_sprite(atlas, "footprints", ids_.footprints, out_error)) return false;

    if (!req_sprite(atlas, "fire_halo", ids_.fire_halo, out_error)) return false;
    if (!req_sprite(atlas, "dhurwin_aura", ids_.dhurwin_aura, out_error)) return false;
    if (!req_sprite(atlas, "hint_chalk", ids_.hint_chalk, out_error)) return false;
    if (!req_sprite(atlas, "snowflake_sm", ids_.snowflake_sm, out_error)) return false;
    if (!req_sprite(atlas, "snowflake_lg", ids_.snowflake_lg, out_error)) return false;
    if (!req_sprite(atlas, "ember_spark", ids_.ember_spark, out_error)) return false;
    if (!req_sprite(atlas, "dust_mote", ids_.dust_mote, out_error)) return false;

    for (auto& s : snow_) {
        s.x = rng_.range_float(-16.0f, static_cast<float>(render::kInternalWidth) + 16.0f);
        s.y = rng_.range_float(-16.0f, static_cast<float>(render::kInternalHeight) + 16.0f);
        s.vx = rng_.range_float(-18.0f, -6.0f);
        s.vy = rng_.range_float(16.0f, 34.0f);
        s.large = rng_.next_float() < 0.30f;
    }

    for (auto& e : embers_) {
        respawn_ember(e, {472.0f, 286.0f, 24.0f});
    }
    terrain_cached_ = false;

    return true;
}

void Day5Presenter::ensure_terrain_cache(const gameplay::Day5Slice& slice) const noexcept {
    if (terrain_cached_) {
        return;
    }
    constexpr int cols = gameplay::Day5Slice::kGridCols;
    constexpr int rows = gameplay::Day5Slice::kGridRows;
    for (int ty = 0; ty < rows; ++ty) {
        for (int tx = 0; tx < cols; ++tx) {
            auto& out = terrain_cache_[static_cast<std::size_t>(ty * cols + tx)];
            out = TerrainCellVisual{};
            if (!slice.is_playable_tile(tx, ty)) {
                continue;
            }
            out.playable = true;
            const auto cell = slice.grid().tile_at(tx, ty);
            out.z = slice.grid().z_for_tier(cell.elevation);

            const bool north_exists = slice.is_playable_tile(tx, ty - 1);
            const bool east_exists = slice.is_playable_tile(tx + 1, ty);
            const bool south_exists = slice.is_playable_tile(tx, ty + 1);
            const std::uint8_t south_tier =
                south_exists ? slice.grid().tile_at(tx, ty + 1).elevation : 0U;
            const bool is_drop_edge = !south_exists || south_tier < cell.elevation;
            const bool is_stairs = slice.is_stairs_tile(tx, ty);
            const bool is_bridge = slice.is_bridge_tile(tx, ty);

            if (!north_exists) {
                out.north_edge_id = (tx % 2 == 0) ? ids_.snow_edge_n_0 : ids_.snow_edge_n_1;
            }
            if (!east_exists) {
                out.east_edge_id = (ty % 2 == 0) ? ids_.snow_edge_e_0 : ids_.snow_edge_e_1;
            }
            if (is_stairs) {
                out.top_id = ids_.stone_steps;
                out.extra_stair_drop = is_drop_edge;
            } else {
                out.top_id = ((tx * 3 + ty * 5) % 3 == 0) ? ids_.snow_top_1 : ids_.snow_top_0;
            }
            if (!east_exists && is_drop_edge) {
                out.flank_rows = !south_exists ? 2U : 1U;
            }
            if (is_drop_edge && !is_stairs && !is_bridge) {
                const int cr = std::clamp(
                    !south_exists ? 2 : static_cast<int>(cell.elevation - south_tier), 0, 2);
                out.cliff_rows = static_cast<std::uint8_t>(cr);
                for (int c = 0; c < cr; ++c) {
                    out.cliff_ids[c] = ids_.cliff_face[(tx * 3 + c * 2) % 3];
                }
            }
        }
    }
    terrain_cached_ = true;
}

void Day5Presenter::reset_visuals() noexcept {
    camera_initialized_ = false;
    lookout_offset_ = {0.0f, -12.0f};
    track_count_ = 0U;
    track_cursor_ = 0U;
}

math::Vec2 Day5Presenter::compute_camera(const gameplay::Day5Slice& slice,
                                         float alpha) const noexcept {
    const math::Vec3 henry = math::lerp(slice.henry_prev_pos(), slice.henry_pos(), alpha);
    const math::Vec2 screen = math::project_oblique(henry);

    const float world_w = static_cast<float>(gameplay::Day5Slice::kGridCols) * gameplay::Day5Slice::kTileSize;
    const float world_h = static_cast<float>(gameplay::Day5Slice::kGridRows) * gameplay::Day5Slice::kTileSize;

    const float target_x = std::clamp(
        screen.x - static_cast<float>(render::kInternalWidth) * 0.5f + lookout_offset_.x,
        0.0f,
        world_w - static_cast<float>(render::kInternalWidth));
    const float target_y = std::clamp(
        screen.y - static_cast<float>(render::kInternalHeight) * 0.52f + lookout_offset_.y,
        0.0f,
        world_h - static_cast<float>(render::kInternalHeight));
    return {target_x, target_y};
}

void Day5Presenter::update_visuals(const gameplay::Day5Slice& slice,
                                   float dt_sec,
                                   float alpha) noexcept {
    const math::Vec3 henry = math::lerp(slice.henry_prev_pos(), slice.henry_pos(), alpha);
    const auto cell = slice.grid().sample_world(henry.xy());
    const bool lookout = physics::has_flag(cell.flags, physics::TileFlag::VantageLookout);
    const math::Vec2 target_lookout = lookout ? math::Vec2{34.0f, -26.0f} : math::Vec2{0.0f, -12.0f};
    if (!camera_initialized_) {
        lookout_offset_ = target_lookout;
    } else {
        const float lk = 1.0f - std::exp(-3.5f * std::max(0.0f, dt_sec));
        lookout_offset_ = math::lerp(lookout_offset_, target_lookout, lk);
    }

    const math::Vec2 target_cam = compute_camera(slice, alpha);
    if (!camera_initialized_) {
        camera_pos_ = target_cam;
        last_track_pos_ = slice.henry_pos();
        camera_initialized_ = true;
        // Seed falling snow in true world space centered on the initial viewport
        for (auto& s : snow_) {
            s.x = camera_pos_.x + rng_.range_float(-16.0f, static_cast<float>(render::kInternalWidth) + 16.0f);
            s.y = camera_pos_.y + rng_.range_float(-16.0f, static_cast<float>(render::kInternalHeight) + 16.0f);
        }
    } else {
        const float k = 1.0f - std::exp(-10.0f * std::max(0.0f, dt_sec));
        camera_pos_ = math::lerp(camera_pos_, target_cam, k);
    }

    // Drop persistent solitary boot footprints behind Henry in fresh snow (Foreshadowing Matrix!)
    if ((slice.henry_pos().xy() - last_track_pos_.xy()).length() >= 18.0f) {
        last_track_pos_ = slice.henry_pos();
        henry_tracks_[track_cursor_] = slice.henry_pos();
        track_cursor_ = (track_cursor_ + 1U) % kFootprintHistory;
        track_count_ = std::min(kFootprintHistory, track_count_ + 1U);
    }

    // Update falling alpine snow in true world space (1.0x world parallax -> zero camera sawtooth jitter!)
    const float wind_mult = 0.7f + slice.wind_exposure() * 1.1f;
    const float min_x = camera_pos_.x - 16.0f;
    const float min_y = camera_pos_.y - 16.0f;
    constexpr float kSpanW = static_cast<float>(render::kInternalWidth) + 32.0f;
    constexpr float kSpanH = static_cast<float>(render::kInternalHeight) + 32.0f;
    for (auto& s : snow_) {
        s.x += (s.vx * wind_mult + std::sin(slice.elapsed_sec() * 1.5f + s.y * 0.05f) * 3.0f) * dt_sec;
        s.y += s.vy * dt_sec;
        if (s.x < min_x) {
            s.x += kSpanW * std::ceil((min_x - s.x) / kSpanW);
        } else if (s.x >= min_x + kSpanW) {
            s.x -= kSpanW * std::ceil((s.x - (min_x + kSpanW)) / kSpanW);
        }
        if (s.y < min_y) {
            s.y += kSpanH * std::ceil((min_y - s.y) / kSpanH);
        } else if (s.y >= min_y + kSpanH) {
            s.y -= kSpanH * std::ceil((s.y - (min_y + kSpanH)) / kSpanH);
        }
    }

    if (slice.firecraft().lit) {
        for (auto& e : embers_) {
            e.life += dt_sec;
            e.y -= 15.0f * dt_sec;
            e.x += (e.drift + std::sin(slice.elapsed_sec() * 5.0f + e.y * 0.2f) * 6.0f) * dt_sec;
            if (e.life >= e.max_life) {
                respawn_ember(e, slice.fire_pos());
                e.life = 0.0f;
            }
        }
    }
}

void Day5Presenter::sync_frame_params(const gameplay::Day5Slice& slice,
                                      render::FrameParams& params,
                                      float alpha) const noexcept {
    const math::Vec2 cam = camera_initialized_ ? camera_pos_ : compute_camera(slice, alpha);
    const math::Vec2 cam_int{std::floor(cam.x), std::floor(cam.y)};
    const math::Vec2 cam_frac{cam.x - cam_int.x, cam.y - cam_int.y};
    const math::Vec2 fire_screen = math::project_oblique(slice.fire_pos()) - cam_int;
    const math::Vec2 dh_screen = math::project_oblique(slice.companion().pos) - cam_int;

    params.time_sec = slice.elapsed_sec();
    params.camera_pos = cam;
    params.camera_frac = slice.journal_open() ? math::Vec2{0.0f, 0.0f} : cam_frac;
    params.fire_screen_px = {fire_screen.x, fire_screen.y - 6.0f};
    params.fire_radius_px = slice.firecraft().lit ? 96.0f : 1.0f;
    params.fire_intensity = slice.firecraft().lit ? 1.0f : 0.0f;

    const bool dhurwin_visible = slice.companion().phase != gameplay::DhurwinPhase::Hidden;
    params.dhurwin_screen_px = {dh_screen.x, dh_screen.y - 14.0f};
    params.dhurwin_radius_px = dhurwin_visible ? 36.0f : 1.0f;
    params.call_dhurwin_pulse = dhurwin_visible ? slice.companion().call_ripple : 0.0f;

    params.journal_open = slice.journal_open();
    if (params.journal_open) {
        // Keep open Sketchbook Journal parchment clean and free of frost/dread occlusion
        params.warmth = 100.0f;
        params.dread = 0.0f;
        params.collapse_fade = 0.0f;
    } else {
        params.warmth = slice.survival().warmth;
        params.dread = slice.survival().dread;
        params.collapse_fade = slice.collapse_fade();
    }
}

void Day5Presenter::build_batch(const gameplay::Day5Slice& slice,
                                const assets::SpriteAtlas& atlas,
                                render::SpriteBatchQueue& batch,
                                float alpha) const noexcept {
    batch.clear();

    const math::Vec2 cam = camera_initialized_ ? camera_pos_ : compute_camera(slice, alpha);
    const math::Vec2 cam_int{std::floor(cam.x), std::floor(cam.y)};

    // If Henry's Sketchbook Journal is open, emit ONLY the crisp Journal ink pages
    if (slice.journal_open()) {
        render::pixel_ui::push_journal_pages(batch, slice.narrative().journal());
        batch.build(cam_int);
        return;
    }

    auto push_sprite = [&](assets::SpriteId id,
                           math::Vec3 pos,
                           render::RenderLayer layer,
                           float ax = 0.5f,
                           float ay = 1.0f,
                           std::uint8_t flags = render::SpriteFlags::None,
                           float srx = 0.0f,
                           float sry = 0.0f,
                           render::ColorRGBA tint = {1.0f, 1.0f, 1.0f, 1.0f},
                           float effect_tag = render::kEffectCrispPixel,
                           float sort_y_offset = 0.0f) {
        render::SpriteDrawCommand cmd{};
        cmd.world_pos = pos;
        cmd.sort_y_offset = sort_y_offset;
        cmd.region = atlas.get(id);
        cmd.anchor_x = ax;
        cmd.anchor_y = ay;
        cmd.tint = tint;
        cmd.layer = layer;
        cmd.flags = flags;
        cmd.effect_tag = effect_tag;
        cmd.shadow_radius_x = srx;
        cmd.shadow_radius_y = sry;
        batch.push(cmd);
    };

    // Cull terrain tiles outside the visible 480x270 camera frustum (+margin) for peak speed
    const int min_tx = std::max(0, static_cast<int>(cam.x / gameplay::Day5Slice::kTileSize) - 2);
    const int max_tx = std::min(gameplay::Day5Slice::kGridCols - 1,
                                static_cast<int>((cam.x + render::kInternalWidth) / gameplay::Day5Slice::kTileSize) + 2);
    const int min_ty = std::max(0, static_cast<int>(cam.y / gameplay::Day5Slice::kTileSize) - 3);
    const int max_ty = std::min(gameplay::Day5Slice::kGridRows - 1,
                                static_cast<int>((cam.y + render::kInternalHeight) / gameplay::Day5Slice::kTileSize) + 5);

    // --- 1. Stepped Oblique Pine Basin Terrain + Craggy Cliffs + Solid Stairs (precomputed O(1) cache) ---
    ensure_terrain_cache(slice);
    constexpr int cols = gameplay::Day5Slice::kGridCols;
    for (int ty = min_ty; ty <= max_ty; ++ty) {
        const float wy = static_cast<float>(ty) * gameplay::Day5Slice::kTileSize;
        const std::size_t row_base = static_cast<std::size_t>(ty * cols);
        for (int tx = min_tx; tx <= max_tx; ++tx) {
            const auto& tc = terrain_cache_[row_base + static_cast<std::size_t>(tx)];
            if (!tc.playable) {
                continue;
            }
            const float wx = static_cast<float>(tx) * gameplay::Day5Slice::kTileSize;
            const float z = tc.z;

            if (tc.north_edge_id != assets::kInvalidSprite) {
                push_sprite(tc.north_edge_id,
                            {wx, wy - 10.0f, z},
                            render::RenderLayer::TerrainGround,
                            0.0f,
                            0.0f);
            }
            if (tc.east_edge_id != assets::kInvalidSprite) {
                push_sprite(tc.east_edge_id,
                            {wx + 14.0f, wy, z},
                            render::RenderLayer::TerrainGround,
                            0.0f,
                            0.0f);
            }

            push_sprite(tc.top_id, {wx, wy, z}, render::RenderLayer::TerrainGround, 0.0f, 0.0f);
            if (tc.extra_stair_drop) {
                push_sprite(ids_.stone_steps,
                            {wx, wy + 10.0f, z},
                            render::RenderLayer::TerrainGround,
                            0.0f,
                            0.0f);
            }

            for (std::uint8_t c = 0U; c < tc.flank_rows; ++c) {
                push_sprite(ids_.cliff_east_end,
                            {wx + 12.0f, wy + 12.0f + static_cast<float>(c) * 16.0f, z},
                            render::RenderLayer::TerrainGround,
                            0.0f,
                            0.0f);
            }
            for (std::uint8_t c = 0U; c < tc.cliff_rows; ++c) {
                push_sprite(tc.cliff_ids[c],
                            {wx, wy + 12.0f + static_cast<float>(c) * 16.0f, z},
                            render::RenderLayer::TerrainGround,
                            0.0f,
                            0.0f);
            }
        }
    }

    // --- 2. Solitary Henry Boot Tracks in Snow + Mossy Log Bridge ---
    for (std::size_t i = 0; i < track_count_; ++i) {
        push_sprite(ids_.footprints,
                    henry_tracks_[i],
                    render::RenderLayer::TerrainGround,
                    0.5f,
                    0.5f);
    }
    push_sprite(ids_.log_bridge,
                {348.0f, 356.0f, 12.0f},
                render::RenderLayer::TerrainGround,
                0.5f,
                0.5f);

    // --- 3. Landmarks: Hollow Spruce Windbreak, Raven, Pickups, Hints, Pines ---
    push_sprite(ids_.spruce_windbreak,
                slice.shelter_pos(),
                render::RenderLayer::World,
                0.5f,
                0.9f,
                render::SpriteFlags::CastContactShadow,
                22.0f,
                7.0f);

    push_sprite(ids_.raven_perched,
                slice.raven_pos(),
                render::RenderLayer::World,
                0.5f,
                1.0f,
                render::SpriteFlags::CastContactShadow,
                10.0f,
                3.0f);

    for (const auto& p : slice.pickups()) {
        if (p.collected) continue;
        push_sprite(p.kind == gameplay::PickupKind::BirchBark ? ids_.birch_bark : ids_.deadfall_twigs,
                    p.pos,
                    render::RenderLayer::World,
                    0.5f,
                    0.85f,
                    render::SpriteFlags::CastContactShadow,
                    9.0f,
                    3.0f);
    }

    // Hints (Chalked Pine Stump + Impossible Shepherd Cairns + Pass 2 Boiling Pastel Glow!)
    for (const auto& h : slice.companion().hints) {
        push_sprite(h.is_cairn ? ids_.cairn_hint : ids_.stump_hint,
                    h.pos,
                    render::RenderLayer::World,
                    0.5f,
                    0.95f,
                    render::SpriteFlags::CastContactShadow,
                    10.0f,
                    4.0f);
        // Subtle boiling crayon accent drawing the eye to "The Hint"
        push_sprite(ids_.hint_chalk,
                    {h.pos.x, h.pos.y - 12.0f, h.pos.z},
                    render::RenderLayer::CrayonEmissive,
                    0.5f,
                    0.5f,
                    render::SpriteFlags::None,
                    0.0f,
                    0.0f,
                    {1.0f, 0.94f, 0.78f, h.discovered ? 0.55f : 0.90f},
                    render::kEffectCrayon);
    }

    // Framing Alpine Pines & Snow-Capped Boulders (single source of truth from Day5Slice)
    for (const auto& t : slice.pines()) {
        push_sprite(t.tall ? ids_.pine_tall : ids_.pine_small,
                    t.pos,
                    render::RenderLayer::World,
                    0.5f,
                    0.95f,
                    render::SpriteFlags::CastContactShadow,
                    t.tall ? 14.0f : 10.0f,
                    5.0f);
    }

    for (const auto& b : slice.boulders()) {
        push_sprite(ids_.boulder_snow,
                    b,
                    render::RenderLayer::World,
                    0.5f,
                    0.95f,
                    render::SpriteFlags::CastContactShadow,
                    10.0f,
                    4.0f);
    }

    for (const auto& g : slice.sedge_tufts()) {
        push_sprite(ids_.grass_tuft, g, render::RenderLayer::World);
    }

    // --- 4. Stone Fire Ring (Unlit -> Crackling Lit Campfire + Pass 2 Glow) ---
    if (slice.firecraft().lit) {
        const int ff = static_cast<int>(slice.elapsed_sec() * 6.5f) & 1;
        push_sprite(ff == 0 ? ids_.firepit_lit_0 : ids_.firepit_lit_1,
                    slice.fire_pos(),
                    render::RenderLayer::World,
                    0.5f,
                    0.82f,
                    render::SpriteFlags::CastContactShadow,
                    13.0f,
                    5.0f);
        push_sprite(ids_.fire_halo,
                    {slice.fire_pos().x, slice.fire_pos().y - 6.0f, slice.fire_pos().z},
                    render::RenderLayer::CrayonEmissive,
                    0.5f,
                    0.55f,
                    render::SpriteFlags::None,
                    0.0f,
                    0.0f,
                    {1.0f, 0.94f, 0.84f, 0.72f},
                    render::kEffectCrayon);
    } else {
        push_sprite(ids_.firepit_unlit,
                    slice.fire_pos(),
                    render::RenderLayer::World,
                    0.5f,
                    0.82f,
                    render::SpriteFlags::CastContactShadow,
                    12.0f,
                    5.0f);
    }

    // --- 5. Dhurwin Mulyall + 3-Second Fading Pastel Dust Trail ---
    const auto& comp = slice.companion();
    if (comp.phase != gameplay::DhurwinPhase::Hidden) {
        for (const auto& m : comp.dust_trail) {
            if (m.age_sec >= gameplay::CompanionState::kDustLifetimeSec) continue;
            const float fade = 1.0f - (m.age_sec / gameplay::CompanionState::kDustLifetimeSec);
            push_sprite(ids_.dust_mote,
                        m.pos,
                        render::RenderLayer::CrayonEmissive,
                        0.5f,
                        0.5f,
                        render::SpriteFlags::None,
                        0.0f,
                        0.0f,
                        {0.96f, 0.85f, 0.65f, fade * 0.85f},
                        render::kEffectCrayon);
        }

        assets::SpriteId dh_id = ids_.dhurwin_idle;
        if (comp.phase == gameplay::DhurwinPhase::AtCampfire && !comp.moving) {
            dh_id = ids_.dhurwin_sit;
        } else if (comp.moving) {
            dh_id = ids_.dhurwin_walk;
        } else if (comp.pointing) {
            dh_id = ids_.dhurwin_point;
        }
        const std::uint8_t dh_flags =
            render::SpriteFlags::CastContactShadow |
            (comp.facing_left ? render::SpriteFlags::FlipX : render::SpriteFlags::None);
        push_sprite(dh_id,
                    comp.pos,
                    render::RenderLayer::World,
                    0.5f,
                    0.96f,
                    dh_flags,
                    10.0f,
                    4.0f);

        push_sprite(ids_.dhurwin_aura,
                    {comp.pos.x, comp.pos.y - 14.0f, comp.pos.z},
                    render::RenderLayer::CrayonEmissive,
                    0.5f,
                    0.5f,
                    render::SpriteFlags::None,
                    0.0f,
                    0.0f,
                    {1.0f, 0.92f, 0.80f, 0.56f},
                    render::kEffectCrayon);
    }

    // --- 6. Playable Henry Dorian ---
    math::Vec3 henry = math::lerp(slice.henry_prev_pos(), slice.henry_pos(), alpha);
    assets::SpriteId h_id = ids_.henry_idle_0;
    if (slice.firecraft().active) {
        h_id = ids_.henry_flint;
    } else if (slice.henry_climbing()) {
        h_id = ids_.henry_climb;
    } else if (slice.henry_moving()) {
        const int stride = static_cast<int>(slice.henry_anim_t()) & 1;
        h_id = (stride == 0) ? ids_.henry_walk_0 : ids_.henry_walk_1;
        henry.z += (stride == 1) ? 1.0f : 0.0f;
    } else if (slice.henry_shivering()) {
        h_id = ids_.henry_shiver;
    }
    const std::uint8_t h_flags =
        render::SpriteFlags::CastContactShadow |
        (slice.henry_facing_left() ? render::SpriteFlags::FlipX : render::SpriteFlags::None);
    push_sprite(h_id, henry, render::RenderLayer::World, 0.5f, 0.96f, h_flags, 8.0f, 3.5f);

    // --- 7. World-Space Falling Snow & Rising Campfire Embers (zero sawtooth camera jitter!) ---
    for (const auto& s : snow_) {
        push_sprite(s.large ? ids_.snowflake_lg : ids_.snowflake_sm,
                    {s.x, s.y, 0.0f},
                    render::RenderLayer::Weather,
                    0.5f,
                    0.5f,
                    render::SpriteFlags::None,
                    0.0f,
                    0.0f,
                    {1.0f, 1.0f, 1.0f, s.large ? 0.90f : 0.72f},
                    render::kEffectCrispPixel);
    }
    if (slice.firecraft().lit) {
        for (const auto& e : embers_) {
            const float fade = 1.0f - (e.life / std::max(e.max_life, 0.01f));
            push_sprite(ids_.ember_spark,
                        {e.x, e.y + slice.fire_pos().z, slice.fire_pos().z},
                        render::RenderLayer::Weather,
                        0.5f,
                        0.5f,
                        render::SpriteFlags::None,
                        0.0f,
                        0.0f,
                        {1.0f, 0.84f + 0.14f * fade, 0.56f, fade},
                        render::kEffectCrispPixel);
        }
    }

    // --- 8. Crisp 480x270 Diegetic Pixel UI ---
    if (slice.firecraft().active) {
        const math::Vec2 hs = math::project_oblique(henry) - cam;
        const bool dhurwin_guiding =
            (comp.phase != gameplay::DhurwinPhase::Hidden) &&
            ((henry.xy() - comp.pos.xy()).length() <= 96.0f);
        render::pixel_ui::push_firecraft_rhythm(batch, hs.x, hs.y, slice.firecraft(), dhurwin_guiding);
    }
    if (!slice.active_dialogue_line().empty()) {
        render::pixel_ui::push_dialogue_slip(
            batch, slice.active_speaker(), slice.active_dialogue_line());
    }
    if (!slice.context_prompt().empty()) {
        render::pixel_ui::push_context_prompt(batch, slice.context_prompt());
    }

    const float pad = static_cast<float>(render::kOverscanPad);
    batch.build(cam_int, {pad, pad});
}

} // namespace dorian::game
