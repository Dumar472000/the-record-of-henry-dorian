#include "act1_presenter.hpp"

#include "dorian/render/pixel_ui.hpp"

#include <algorithm>
#include <array>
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
        out_error = "Act1Presenter missing sprite: " + std::string(name);
        return false;
    }
    return true;
}

} // namespace

bool Act1Presenter::init(const assets::SpriteAtlas& atlas, std::string& out_error) {
    if (!req_sprite(atlas, "henry_bare_idle", ids_.henry_bare_idle, out_error)) return false;
    if (!req_sprite(atlas, "henry_bare_walk_0", ids_.henry_bare_walk_0, out_error)) return false;
    if (!req_sprite(atlas, "henry_bare_walk_1", ids_.henry_bare_walk_1, out_error)) return false;
    if (!req_sprite(atlas, "henry_bare_climb", ids_.henry_bare_climb, out_error)) return false;

    if (!req_sprite(atlas, "henry_wrap_idle", ids_.henry_wrap_idle, out_error)) return false;
    if (!req_sprite(atlas, "henry_wrap_walk_0", ids_.henry_wrap_walk_0, out_error)) return false;
    if (!req_sprite(atlas, "henry_wrap_walk_1", ids_.henry_wrap_walk_1, out_error)) return false;
    if (!req_sprite(atlas, "henry_wrap_climb", ids_.henry_wrap_climb, out_error)) return false;
    if (!req_sprite(atlas, "henry_wrap_flint", ids_.henry_wrap_flint, out_error)) return false;

    if (!req_sprite(atlas, "raven_peck", ids_.raven_peck, out_error)) return false;
    if (!req_sprite(atlas, "raven_fly", ids_.raven_fly, out_error)) return false;
    if (!req_sprite(atlas, "snow_rabbit_burrow", ids_.snow_rabbit_burrow, out_error)) return false;
    if (!req_sprite(atlas, "wraps_bundle", ids_.wraps_bundle, out_error)) return false;
    if (!req_sprite(atlas, "fallen_spruce", ids_.fallen_spruce, out_error)) return false;
    if (!req_sprite(atlas, "ice_crag", ids_.ice_crag, out_error)) return false;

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
    if (!req_sprite(atlas, "footprints", ids_.footprints, out_error)) return false;
    if (!req_sprite(atlas, "blood_trail_0", ids_.blood_trail_0, out_error)) return false;
    if (!req_sprite(atlas, "blood_trail_1", ids_.blood_trail_1, out_error)) return false;
    if (!req_sprite(atlas, "cold_firepit", ids_.cold_firepit, out_error)) return false;
    if (!req_sprite(atlas, "cold_twigs", ids_.cold_twigs, out_error)) return false;
    if (!req_sprite(atlas, "snowflake_sm", ids_.snowflake_sm, out_error)) return false;
    if (!req_sprite(atlas, "snowflake_lg", ids_.snowflake_lg, out_error)) return false;

    for (auto& s : snow_) {
        s.x = rng_.range_float(-16.0f, static_cast<float>(render::kInternalWidth) + 16.0f);
        s.y = rng_.range_float(-16.0f, static_cast<float>(render::kInternalHeight) + 16.0f);
        s.vx = rng_.range_float(-24.0f, -10.0f);
        s.vy = rng_.range_float(20.0f, 40.0f);
        s.large = rng_.next_float() < 0.34f;
    }
    terrain_cached_ = false;

    return true;
}

void Act1Presenter::ensure_terrain_cache(const gameplay::Act1HollowScene& scene) const noexcept {
    if (terrain_cached_) {
        return;
    }
    constexpr int cols = gameplay::Act1HollowScene::kGridCols;
    constexpr int rows = gameplay::Act1HollowScene::kGridRows;
    for (int ty = 0; ty < rows; ++ty) {
        for (int tx = 0; tx < cols; ++tx) {
            auto& out = terrain_cache_[static_cast<std::size_t>(ty * cols + tx)];
            out = TerrainCellVisual{};
            if (!scene.is_playable_tile(tx, ty)) {
                continue;
            }
            out.playable = true;
            const auto cell = scene.grid().tile_at(tx, ty);
            out.z = scene.grid().z_for_tier(cell.elevation);

            const bool north_exists = scene.is_playable_tile(tx, ty - 1);
            const bool east_exists = scene.is_playable_tile(tx + 1, ty);
            const bool south_exists = scene.is_playable_tile(tx, ty + 1);
            const std::uint8_t south_tier =
                south_exists ? scene.grid().tile_at(tx, ty + 1).elevation : 0U;
            const bool is_drop_edge = !south_exists || south_tier < cell.elevation;

            if (!north_exists) {
                out.north_edge_id = (tx % 2 == 0) ? ids_.snow_edge_n_0 : ids_.snow_edge_n_1;
            }
            if (!east_exists) {
                out.east_edge_id = (ty % 2 == 0) ? ids_.snow_edge_e_0 : ids_.snow_edge_e_1;
            }
            out.top_id = ((tx * 7 + ty * 13) % 5 == 0) ? ids_.snow_top_1 : ids_.snow_top_0;

            if (!east_exists && is_drop_edge) {
                out.flank_rows = !south_exists ? 2U : 1U;
            }
            if (is_drop_edge) {
                if (scene.is_stairs_tile(tx, ty) && south_exists) {
                    out.stair_drop = true;
                } else {
                    const int cr = !south_exists ? 2 : 1;
                    out.cliff_rows = static_cast<std::uint8_t>(cr);
                    for (int c = 0; c < cr; ++c) {
                        out.cliff_ids[c] = ids_.cliff_face[(tx + ty + c) % 3];
                    }
                }
            }
        }
    }
    terrain_cached_ = true;
}

void Act1Presenter::reset_visuals() noexcept {
    camera_initialized_ = false;
    lookout_offset_ = {0.0f, -14.0f};
    track_count_ = 0U;
    track_cursor_ = 0U;
}

math::Vec2 Act1Presenter::compute_camera(const gameplay::Act1HollowScene& scene,
                                         float alpha) const noexcept {
    const math::Vec3 henry = math::lerp(scene.henry_prev_pos(), scene.henry_pos(), alpha);
    const math::Vec2 screen = math::project_oblique(henry);

    const float world_w =
        static_cast<float>(gameplay::Act1HollowScene::kGridCols) * gameplay::Act1HollowScene::kTileSize;
    const float world_h =
        static_cast<float>(gameplay::Act1HollowScene::kGridRows) * gameplay::Act1HollowScene::kTileSize;

    const float target_x = std::clamp(
        screen.x - static_cast<float>(render::kInternalWidth) * 0.5f + lookout_offset_.x,
        0.0f,
        world_w - static_cast<float>(render::kInternalWidth));
    const float target_y = std::clamp(
        screen.y - static_cast<float>(render::kInternalHeight) * 0.54f + lookout_offset_.y,
        0.0f,
        world_h - static_cast<float>(render::kInternalHeight));
    return {target_x, target_y};
}

void Act1Presenter::update_visuals(const gameplay::Act1HollowScene& scene,
                                   float dt_sec,
                                   float alpha) noexcept {
    const math::Vec3 henry = math::lerp(scene.henry_prev_pos(), scene.henry_pos(), alpha);
    const auto cell = scene.grid().sample_world(henry.xy());
    const bool lookout = physics::has_flag(cell.flags, physics::TileFlag::VantageLookout);
    const math::Vec2 target_lookout = lookout ? math::Vec2{22.0f, -24.0f} : math::Vec2{0.0f, -14.0f};
    if (!camera_initialized_) {
        lookout_offset_ = target_lookout;
    } else {
        const float lk = 1.0f - std::exp(-3.5f * std::max(0.0f, dt_sec));
        lookout_offset_ = math::lerp(lookout_offset_, target_lookout, lk);
    }

    const math::Vec2 target_cam = compute_camera(scene, alpha);
    if (!camera_initialized_) {
        camera_pos_ = target_cam;
        last_track_pos_ = scene.henry_pos();
        camera_initialized_ = true;
        for (auto& s : snow_) {
            s.x = camera_pos_.x + rng_.range_float(-16.0f, static_cast<float>(render::kInternalWidth) + 16.0f);
            s.y = camera_pos_.y + rng_.range_float(-16.0f, static_cast<float>(render::kInternalHeight) + 16.0f);
        }
    } else {
        const float k = 1.0f - std::exp(-10.0f * std::max(0.0f, dt_sec));
        camera_pos_ = math::lerp(camera_pos_, target_cam, k);
    }

    if ((scene.henry_pos().xy() - last_track_pos_.xy()).length() >= 18.0f) {
        last_track_pos_ = scene.henry_pos();
        henry_tracks_[track_cursor_] = scene.henry_pos();
        track_cursor_ = (track_cursor_ + 1U) % kFootprintHistory;
        track_count_ = std::min(kFootprintHistory, track_count_ + 1U);
    }

    const float wind_mult = 0.85f + scene.wind_exposure() * 1.15f;
    const float min_x = camera_pos_.x - 16.0f;
    const float min_y = camera_pos_.y - 16.0f;
    constexpr float kSpanW = static_cast<float>(render::kInternalWidth) + 32.0f;
    constexpr float kSpanH = static_cast<float>(render::kInternalHeight) + 32.0f;
    for (auto& s : snow_) {
        s.x += (s.vx * wind_mult + std::sin(scene.elapsed_sec() * 1.8f + s.y * 0.05f) * 4.0f) * dt_sec;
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
}

void Act1Presenter::sync_frame_params(const gameplay::Act1HollowScene& scene,
                                      render::FrameParams& params,
                                      float alpha,
                                      float transition_fade) const noexcept {
    const math::Vec2 cam = camera_initialized_ ? camera_pos_ : compute_camera(scene, alpha);
    const math::Vec2 cam_int{std::floor(cam.x), std::floor(cam.y)};
    const math::Vec2 cam_frac{cam.x - cam_int.x, cam.y - cam_int.y};

    params.time_sec = scene.elapsed_sec();
    params.camera_pos = cam;
    params.camera_frac = scene.journal_open() ? math::Vec2{0.0f, 0.0f} : cam_frac;
    params.palette = render::ActPalette::Act1WhiteExpanse;

    // Zero warm crayon/pastel bloom in Act I (strict Art Bible isolation contrast!)
    params.fire_screen_px = {0.0f, 0.0f};
    params.fire_radius_px = 1.0f;
    params.fire_intensity = 0.0f;
    params.dhurwin_screen_px = {0.0f, 0.0f};
    params.dhurwin_radius_px = 1.0f;
    params.call_dhurwin_pulse = 0.0f;

    params.journal_open = scene.journal_open();
    if (params.journal_open) {
        params.warmth = 100.0f;
        params.dread = 0.0f;
        params.collapse_fade = 0.0f;
    } else {
        params.warmth = scene.survival().warmth;
        params.dread = scene.survival().dread;
        params.collapse_fade = std::max(scene.collapse_fade(), transition_fade);
    }
}

void Act1Presenter::build_batch(const gameplay::Act1HollowScene& scene,
                                const assets::SpriteAtlas& atlas,
                                render::SpriteBatchQueue& batch,
                                float alpha) const noexcept {
    batch.clear();

    const math::Vec2 cam = camera_initialized_ ? camera_pos_ : compute_camera(scene, alpha);
    const math::Vec2 cam_int{std::floor(cam.x), std::floor(cam.y)};

    if (scene.journal_open()) {
        render::pixel_ui::push_journal_pages(batch, scene.narrative().journal());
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

    const int min_tx = std::max(0, static_cast<int>(cam.x / gameplay::Act1HollowScene::kTileSize) - 2);
    const int max_tx = std::min(
        gameplay::Act1HollowScene::kGridCols - 1,
        static_cast<int>((cam.x + render::kInternalWidth) / gameplay::Act1HollowScene::kTileSize) + 2);
    const int min_ty = std::max(0, static_cast<int>(cam.y / gameplay::Act1HollowScene::kTileSize) - 3);
    const int max_ty = std::min(
        gameplay::Act1HollowScene::kGridRows - 1,
        static_cast<int>((cam.y + render::kInternalHeight) / gameplay::Act1HollowScene::kTileSize) + 5);

    // --- 1. Stepped Oblique Snow Bowl Terrain + Icy Cliffs + Carved Steps (precomputed O(1) cache) ---
    ensure_terrain_cache(scene);
    constexpr int cols = gameplay::Act1HollowScene::kGridCols;
    for (int ty = min_ty; ty <= max_ty; ++ty) {
        const float wy = static_cast<float>(ty) * gameplay::Act1HollowScene::kTileSize;
        const std::size_t row_base = static_cast<std::size_t>(ty * cols);
        for (int tx = min_tx; tx <= max_tx; ++tx) {
            const auto& tc = terrain_cache_[row_base + static_cast<std::size_t>(tx)];
            if (!tc.playable) {
                continue;
            }
            const float wx = static_cast<float>(tx) * gameplay::Act1HollowScene::kTileSize;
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

            for (std::uint8_t c = 0U; c < tc.flank_rows; ++c) {
                push_sprite(ids_.cliff_east_end,
                            {wx + 12.0f, wy + 12.0f + static_cast<float>(c) * 16.0f, z},
                            render::RenderLayer::TerrainGround,
                            0.0f,
                            0.0f);
            }
            if (tc.stair_drop) {
                push_sprite(ids_.stone_steps,
                            {wx, wy + 10.0f, z},
                            render::RenderLayer::TerrainGround,
                            0.0f,
                            0.0f);
            } else {
                for (std::uint8_t c = 0U; c < tc.cliff_rows; ++c) {
                    push_sprite(tc.cliff_ids[c],
                                {wx, wy + 10.0f + static_cast<float>(c) * 16.0f, z},
                                render::RenderLayer::TerrainGround,
                                0.0f,
                                0.0f);
                }
            }
        }
    }

    // --- 2. Solitary Footprints & Vivid Rabbit Crimson Blood Trail ---
    for (std::size_t i = 0; i < track_count_; ++i) {
        push_sprite(ids_.footprints,
                    henry_tracks_[i],
                    render::RenderLayer::TerrainGround,
                    0.5f,
                    0.5f,
                    render::SpriteFlags::None,
                    0.0f,
                    0.0f,
                    {1.0f, 1.0f, 1.0f, 0.75f});
    }

    const auto& trail = scene.blood_trail();
    for (std::size_t i = 0; i < trail.size(); ++i) {
        push_sprite((i % 2U == 0U) ? ids_.blood_trail_0 : ids_.blood_trail_1,
                    trail[i],
                    render::RenderLayer::TerrainGround,
                    0.5f,
                    0.5f);
    }

    // --- 3. Fallen Spruce Shelter, Ice Crags, Wraps, Cold Twigs, Cold Firepit, Snow Rabbit ---
    push_sprite(ids_.fallen_spruce,
                scene.shelter_pos(),
                render::RenderLayer::World,
                0.5f,
                0.88f,
                render::SpriteFlags::CastContactShadow,
                22.0f,
                7.0f);

    if (!scene.has_wraps()) {
        push_sprite(ids_.wraps_bundle,
                    scene.wraps_pos(),
                    render::RenderLayer::World,
                    0.5f,
                    0.85f,
                    render::SpriteFlags::CastContactShadow,
                    11.0f,
                    4.0f);
    }

    for (const auto& tw : scene.twigs()) {
        if (tw.collected) continue;
        push_sprite(ids_.cold_twigs,
                    tw.pos,
                    render::RenderLayer::World,
                    0.5f,
                    0.85f,
                    render::SpriteFlags::CastContactShadow,
                    8.0f,
                    3.0f);
    }

    push_sprite(ids_.cold_firepit,
                scene.firepit_pos(),
                render::RenderLayer::World,
                0.5f,
                0.85f,
                render::SpriteFlags::CastContactShadow,
                12.0f,
                4.5f);

    // Snow rabbit & crimson burrow (even after tending, burrow remains as stark landmark)
    push_sprite(ids_.snow_rabbit_burrow,
                scene.rabbit_pos(),
                render::RenderLayer::World,
                0.5f,
                0.88f,
                render::SpriteFlags::CastContactShadow,
                15.0f,
                5.0f,
                scene.rabbit_harvested() ? render::ColorRGBA{0.84f, 0.88f, 0.94f, 0.82f}
                                         : render::ColorRGBA{1.0f, 1.0f, 1.0f, 1.0f});

    // Jagged frost-encrusted alpine crags (single source of truth from Act1HollowScene)
    for (const auto& c : scene.crags()) {
        push_sprite(ids_.ice_crag,
                    c,
                    render::RenderLayer::World,
                    0.5f,
                    0.92f,
                    render::SpriteFlags::CastContactShadow,
                    14.0f,
                    5.0f);
    }

    // --- 4. Ravens (Pecking at Henry's Feet -> Flapping Away on Scatter) ---
    for (const auto& r : scene.ravens()) {
        if (r.flying) {
            const float bob = std::sin(r.wing_t) * 3.0f;
            const std::uint8_t r_flags =
                (r.vx < 0.0f) ? render::SpriteFlags::FlipX : render::SpriteFlags::None;
            push_sprite(ids_.raven_fly,
                        {r.pos.x, r.pos.y, r.pos.z + bob},
                        render::RenderLayer::Weather,
                        0.5f,
                        0.6f,
                        r_flags);
        } else {
            const float peck_bob = std::sin(scene.elapsed_sec() * 5.0f + r.pos.x) > 0.4f ? 1.0f : 0.0f;
            push_sprite(ids_.raven_peck,
                        {r.pos.x, r.pos.y + peck_bob, r.pos.z},
                        render::RenderLayer::World,
                        0.5f,
                        0.92f,
                        render::SpriteFlags::CastContactShadow,
                        9.0f,
                        3.0f);
        }
    }

    // --- 5. Playable Henry Dorian (Bare/Tattered Silhouette -> Torn Tarp & Bark Wraps) ---
    math::Vec3 henry = math::lerp(scene.henry_prev_pos(), scene.henry_pos(), alpha);
    assets::SpriteId h_id = scene.bare_state() ? ids_.henry_bare_idle : ids_.henry_wrap_idle;
    if (scene.firecraft().active) {
        h_id = ids_.henry_wrap_flint;
    } else if (scene.henry_climbing()) {
        h_id = scene.bare_state() ? ids_.henry_bare_climb : ids_.henry_wrap_climb;
    } else if (scene.henry_moving()) {
        const bool step1 = (static_cast<int>(scene.henry_anim_t()) & 1) != 0;
        if (scene.bare_state()) {
            h_id = step1 ? ids_.henry_bare_walk_1 : ids_.henry_bare_walk_0;
        } else {
            h_id = step1 ? ids_.henry_wrap_walk_1 : ids_.henry_wrap_walk_0;
        }
        henry.z += step1 ? 1.0f : 0.0f;
    }

    const std::uint8_t h_flags =
        render::SpriteFlags::CastContactShadow |
        (scene.henry_facing_left() ? render::SpriteFlags::FlipX : render::SpriteFlags::None);
    push_sprite(h_id, henry, render::RenderLayer::World, 0.5f, 0.96f, h_flags, 8.0f, 3.5f);

    // --- 6. World-Space Driving Blizzard Snow (zero sawtooth camera jitter!) ---
    for (const auto& s : snow_) {
        push_sprite(s.large ? ids_.snowflake_lg : ids_.snowflake_sm,
                    {s.x, s.y, 0.0f},
                    render::RenderLayer::Weather,
                    0.5f,
                    0.5f,
                    render::SpriteFlags::None,
                    0.0f,
                    0.0f,
                    {1.0f, 1.0f, 1.0f, s.large ? 0.92f : 0.74f});
    }

    // --- 7. Diegetic Pixel UI + Days 2-4 Quiet Shelter Cards ---
    if (scene.shelter_montage_active()) {
        const auto card = scene.day_card_text();
        if (!card.empty()) {
            const float box_w = 336.0f;
            const float box_h = 38.0f;
            const float bx = (static_cast<float>(render::kInternalWidth) - box_w) * 0.5f;
            const float by = (static_cast<float>(render::kInternalHeight) - box_h) * 0.5f;
            render::pixel_ui::push_rect(batch, bx - 1.0f, by - 1.0f, box_w + 2.0f, box_h + 2.0f,
                                        render::pixel_ui::kAlpineBlue);
            render::pixel_ui::push_rect(batch, bx, by, box_w, box_h, render::pixel_ui::kParchment);
            const float text_w = static_cast<float>(card.size()) * 6.0f;
            const float tx = bx + std::max(10.0f, (box_w - text_w) * 0.5f);
            render::pixel_ui::push_text(batch, tx, by + 11.0f, card, render::pixel_ui::kSepiaInk, 1);
            render::pixel_ui::push_text(
                batch, bx + 110.0f, by + 24.0f, "[F] ENDURE THE NIGHT", render::pixel_ui::kAlpineBlue, 1);
        }
    } else {
        if (scene.firecraft().active) {
            const math::Vec2 hs = math::project_oblique(henry) - cam;
            render::pixel_ui::push_firecraft_rhythm(batch, hs.x, hs.y, scene.firecraft(), false);
        }
        if (!scene.active_dialogue_line().empty()) {
            render::pixel_ui::push_dialogue_slip(
                batch, scene.active_speaker(), scene.active_dialogue_line());
        }
        if (!scene.context_prompt().empty()) {
            render::pixel_ui::push_context_prompt(batch, scene.context_prompt());
        }
    }

    const float pad = static_cast<float>(render::kOverscanPad);
    batch.build(cam_int, {pad, pad});
}

} // namespace dorian::game
