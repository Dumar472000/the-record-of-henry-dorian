#include "campfire_scene.hpp"

#include <algorithm>
#include <cmath>
#include <string_view>

namespace dorian::game {

namespace {

bool resolve_sprite(const assets::SpriteAtlas& atlas,
                    std::string_view name,
                    assets::SpriteId& out_id,
                    std::string& out_error) {
    out_id = atlas.find(name);
    if (out_id == assets::kInvalidSprite) {
        out_error = "Missing required sprite in atlas: " + std::string(name);
        return false;
    }
    return true;
}

// Tile mask helper: marks which grid cells belong to the playable alpine ridge vs open sky vista
bool is_ridge_cell(int tx, int ty) noexcept {
    // Upper-left Tier 2 alpine bluff (ty 7..10, tx 0..10)
    if (ty >= 7 && ty <= 10 && tx >= 0 && tx <= 10 - (ty - 7) / 3) {
        return true;
    }
    // Main Campfire Plateau Tier 1 (ty 10..15, sweeping down to scenic overlook on right)
    if (ty >= 10 && ty <= 15) {
        const int max_x = (ty <= 12) ? 20 : ((ty == 13) ? 22 : ((ty == 14) ? 21 : 19));
        if (tx >= 0 && tx <= max_x) {
            return true;
        }
    }
    // Lower foreground snow path Tier 0 (ty 16..18, left and center-left)
    if (ty >= 16 && ty <= 18 && tx >= 0 && tx <= 17 - (ty - 16)) {
        return true;
    }
    return false;
}

bool is_stairs_cell(int tx, int ty) noexcept {
    // Upper steps (Tier 2 -> Tier 1)
    if ((tx == 7 || tx == 8) && (ty == 9 || ty == 10)) {
        return true;
    }
    // Lower steps (Tier 1 -> Tier 0)
    if ((tx == 8 || tx == 9) && (ty == 15 || ty == 16)) {
        return true;
    }
    return false;
}

} // namespace

void CampfireScene::setup_terrain() noexcept {
    using physics::TileFlag;
    for (int ty = 0; ty < kGridRows; ++ty) {
        for (int tx = 0; tx < kGridCols; ++tx) {
            if (!is_ridge_cell(tx, ty)) {
                grid_.set_tile(tx, ty, 0U, static_cast<std::uint8_t>(TileFlag::Blocked));
                continue;
            }
            if (ty <= 9 && tx <= 9) {
                grid_.set_tile(tx, ty, 2U, static_cast<std::uint8_t>(TileFlag::ExposedRidge));
            } else if (ty <= 15) {
                const bool near_fire = (tx >= 11 && tx <= 18 && ty >= 10 && ty <= 13);
                const std::uint8_t flags =
                    near_fire ? static_cast<std::uint8_t>(TileFlag::Sheltered)
                              : static_cast<std::uint8_t>(TileFlag::VantageLookout);
                grid_.set_tile(tx, ty, 1U, flags);
            } else {
                grid_.set_tile(tx, ty, 0U, static_cast<std::uint8_t>(TileFlag::DeepSnow));
            }
        }
    }
}

void CampfireScene::respawn_ember(Ember& e) noexcept {
    e.x = fire_pos_.x + rng_.range_float(-6.0f, 6.0f);
    e.y = fire_pos_.y - fire_pos_.z - 8.0f + rng_.range_float(-3.0f, 2.0f);
    e.max_life = rng_.range_float(0.8f, 1.9f);
    e.life = rng_.range_float(0.0f, e.max_life);
    e.drift = rng_.range_float(-8.0f, 8.0f);
}

bool CampfireScene::init(const assets::SpriteAtlas& atlas, std::string& out_error) {
    if (!resolve_sprite(atlas, "henry_idle_0", ids_.henry_idle_0, out_error)) return false;
    if (!resolve_sprite(atlas, "henry_idle_1", ids_.henry_idle_1, out_error)) return false;
    if (!resolve_sprite(atlas, "henry_walk_0", ids_.henry_walk_0, out_error)) return false;
    if (!resolve_sprite(atlas, "henry_walk_1", ids_.henry_walk_1, out_error)) return false;
    if (!resolve_sprite(atlas, "henry_climb", ids_.henry_climb, out_error)) return false;
    if (!resolve_sprite(atlas, "dhurwin_sit_0", ids_.dhurwin_sit_0, out_error)) return false;
    if (!resolve_sprite(atlas, "dhurwin_sit_1", ids_.dhurwin_sit_1, out_error)) return false;
    if (!resolve_sprite(atlas, "campfire_0", ids_.campfire[0], out_error)) return false;
    if (!resolve_sprite(atlas, "campfire_1", ids_.campfire[1], out_error)) return false;
    if (!resolve_sprite(atlas, "campfire_2", ids_.campfire[2], out_error)) return false;
    if (!resolve_sprite(atlas, "campfire_3", ids_.campfire[3], out_error)) return false;
    if (!resolve_sprite(atlas, "pine_tall", ids_.pine_tall, out_error)) return false;
    if (!resolve_sprite(atlas, "pine_small", ids_.pine_small, out_error)) return false;
    if (!resolve_sprite(atlas, "snow_top_0", ids_.snow_top_0, out_error)) return false;
    if (!resolve_sprite(atlas, "snow_top_1", ids_.snow_top_1, out_error)) return false;
    if (!resolve_sprite(atlas, "snow_warm", ids_.snow_warm, out_error)) return false;
    if (!resolve_sprite(atlas, "snow_edge_n_0", ids_.snow_edge_n_0, out_error)) return false;
    if (!resolve_sprite(atlas, "snow_edge_n_1", ids_.snow_edge_n_1, out_error)) return false;
    if (!resolve_sprite(atlas, "snow_edge_e_0", ids_.snow_edge_e_0, out_error)) return false;
    if (!resolve_sprite(atlas, "snow_edge_e_1", ids_.snow_edge_e_1, out_error)) return false;
    if (!resolve_sprite(atlas, "cliff_face_0", ids_.cliff_face[0], out_error)) return false;
    if (!resolve_sprite(atlas, "cliff_face_1", ids_.cliff_face[1], out_error)) return false;
    if (!resolve_sprite(atlas, "cliff_face_2", ids_.cliff_face[2], out_error)) return false;
    if (!resolve_sprite(atlas, "cliff_east_end", ids_.cliff_east_end, out_error)) return false;
    if (!resolve_sprite(atlas, "stone_steps", ids_.stone_steps, out_error)) return false;
    if (!resolve_sprite(atlas, "log_bench", ids_.log_bench, out_error)) return false;
    if (!resolve_sprite(atlas, "cairn_small", ids_.cairn_small, out_error)) return false;
    if (!resolve_sprite(atlas, "cairn_tall", ids_.cairn_tall, out_error)) return false;
    if (!resolve_sprite(atlas, "boulder_snow", ids_.boulder_snow, out_error)) return false;
    if (!resolve_sprite(atlas, "grass_tuft", ids_.grass_tuft, out_error)) return false;
    if (!resolve_sprite(atlas, "footprints", ids_.footprints, out_error)) return false;
    if (!resolve_sprite(atlas, "fire_halo", ids_.fire_halo, out_error)) return false;
    if (!resolve_sprite(atlas, "dhurwin_aura", ids_.dhurwin_aura, out_error)) return false;
    if (!resolve_sprite(atlas, "hint_chalk", ids_.hint_chalk, out_error)) return false;
    if (!resolve_sprite(atlas, "snowflake_sm", ids_.snowflake_sm, out_error)) return false;
    if (!resolve_sprite(atlas, "snowflake_lg", ids_.snowflake_lg, out_error)) return false;
    if (!resolve_sprite(atlas, "ember_spark", ids_.ember_spark, out_error)) return false;

    setup_terrain();

    // Start Henry comfortably perched by the cedar log bench facing Dhurwin & campfire
    henry_pos_ = {196.0f, 189.0f, 12.0f};
    henry_prev_ = henry_pos_;
    henry_facing_left_ = false;

    // Seed deterministic gentle oblique snowfall
    for (auto& s : snow_) {
        s.x = rng_.range_float(0.0f, static_cast<float>(render::kInternalWidth));
        s.y = rng_.range_float(0.0f, static_cast<float>(render::kInternalHeight));
        s.vx = rng_.range_float(-14.0f, -5.0f);
        s.vy = rng_.range_float(14.0f, 30.0f);
        s.large = rng_.next_float() < 0.32f;
    }

    for (auto& e : embers_) {
        respawn_ember(e);
    }

    return true;
}

void CampfireScene::fixed_update(const input::InputState& input, float dt_sec) noexcept {
    elapsed_sec_ += dt_sec;
    henry_prev_ = henry_pos_;

    const math::Vec2 axis = input.move_axis();
    henry_moving_ = axis.length_sq() > 0.01f;
    if (axis.x < -0.1f) henry_facing_left_ = true;
    if (axis.x > 0.1f) henry_facing_left_ = false;

    const float move_speed = 46.0f;
    physics::ObliqueMoveRequest req{};
    req.position = henry_pos_;
    req.half_extents = {5.0f, 4.0f};
    req.delta_xy = axis * (move_speed * dt_sec);
    req.climb_requested = input.down(input::Action::Climb);
    req.has_stamina = true;

    const auto res = physics::move_with_elevation(grid_, req);
    henry_pos_ = res.position;
    henry_climbing_ = res.climbed;

    // Keep Henry within visual ridge bounds
    henry_pos_.x = std::clamp(henry_pos_.x, 14.0f, 344.0f);
    henry_pos_.y = std::clamp(henry_pos_.y, 118.0f, 286.0f);

    if (henry_moving_) {
        henry_anim_t_ += dt_sec * 6.0f;
    } else {
        henry_anim_t_ += dt_sec * 1.6f;
    }

    // Call Dhurwin triggers a warm expanding pastel chalk ripple
    if (input.just_pressed(input::Action::CallDhurwin)) {
        call_pulse_ = 1.0f;
    }
    if (call_pulse_ > 0.0f) {
        call_pulse_ = std::max(0.0f, call_pulse_ - dt_sec * 0.85f);
    }

    // Update falling snow
    for (auto& s : snow_) {
        s.x += (s.vx + std::sin(elapsed_sec_ * 1.4f + s.y * 0.05f) * 3.0f) * dt_sec;
        s.y += s.vy * dt_sec;
        if (s.y > static_cast<float>(render::kInternalHeight) + 4.0f) {
            s.y = -4.0f;
            s.x = rng_.range_float(0.0f, static_cast<float>(render::kInternalWidth) + 24.0f);
        }
        if (s.x < -6.0f) {
            s.x += static_cast<float>(render::kInternalWidth) + 12.0f;
        }
    }

    // Update rising campfire ember sparks
    for (auto& e : embers_) {
        e.life += dt_sec;
        e.y -= 14.0f * dt_sec;
        e.x += (e.drift + std::sin(elapsed_sec_ * 5.0f + e.y * 0.2f) * 6.0f) * dt_sec;
        if (e.life >= e.max_life) {
            respawn_ember(e);
            e.life = 0.0f;
        }
    }
}

SceneLighting CampfireScene::lighting(float alpha) const noexcept {
    const math::Vec3 henry = math::lerp(henry_prev_, henry_pos_, alpha);
    // Subtle camera breathing tied gently to Henry's exploration while keeping the vista framed
    const math::Vec2 cam{
        std::clamp((henry.x - 196.0f) * 0.14f, -18.0f, 22.0f),
        std::clamp((henry.y - 178.0f) * 0.10f, -10.0f, 14.0f) + 24.0f,
    };

    const math::Vec2 fire_screen = math::project_oblique(fire_pos_) - cam;
    const math::Vec2 dh_screen = math::project_oblique(dhurwin_pos_) - cam;

    return SceneLighting{
        cam,
        {fire_screen.x, fire_screen.y - 6.0f},
        94.0f,
        1.0f,
        {dh_screen.x, dh_screen.y - 13.0f},
        36.0f,
        call_pulse_,
        elapsed_sec_,
    };
}

void CampfireScene::build_batch(const assets::SpriteAtlas& atlas,
                                render::SpriteBatchQueue& batch,
                                float alpha) const noexcept {
    batch.clear();

    const SceneLighting light = lighting(alpha);
    const math::Vec3 henry = math::lerp(henry_prev_, henry_pos_, alpha);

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

    // --- 1. Stepped Oblique Snow Ridge Terrain + Craggy Cliffs + Solid Stone Steps ---
    for (int ty = 0; ty < kGridRows; ++ty) {
        for (int tx = 0; tx < kGridCols; ++tx) {
            if (!is_ridge_cell(tx, ty)) {
                continue;
            }
            const auto cell = grid_.tile_at(tx, ty);
            const float z = grid_.z_for_tier(cell.elevation);
            const float wx = static_cast<float>(tx) * kTileSize;
            const float wy = static_cast<float>(ty) * kTileSize;

            const bool north_exists = is_ridge_cell(tx, ty - 1);
            const bool east_exists = is_ridge_cell(tx + 1, ty);
            const bool south_exists = is_ridge_cell(tx, ty + 1);
            const std::uint8_t south_tier =
                south_exists ? grid_.tile_at(tx, ty + 1).elevation : 0U;
            const bool is_drop_edge = !south_exists || south_tier < cell.elevation;

            // Render organic northern snow crest overflowing into the Monet sky
            if (!north_exists) {
                const assets::SpriteId edge_n =
                    (tx % 2 == 0) ? ids_.snow_edge_n_0 : ids_.snow_edge_n_1;
                push_sprite(edge_n,
                            {wx, wy - 10.0f, z},
                            render::RenderLayer::TerrainGround,
                            0.0f,
                            0.0f);
            }

            // Render organic eastern ridge overhang + tapered craggy bluff flank
            if (!east_exists) {
                const assets::SpriteId edge_e =
                    (ty % 2 == 0) ? ids_.snow_edge_e_0 : ids_.snow_edge_e_1;
                push_sprite(edge_e,
                            {wx + kTileSize - 2.0f, wy, z},
                            render::RenderLayer::TerrainGround,
                            0.0f,
                            0.0f);
                if (is_drop_edge) {
                    const int flank_rows = !south_exists ? (cell.elevation + 2) : 1;
                    for (int c = 0; c < flank_rows; ++c) {
                        push_sprite(ids_.cliff_east_end,
                                    {wx + kTileSize - 4.0f,
                                     wy + kTileSize - 4.0f + static_cast<float>(c) * 16.0f,
                                     z},
                                    render::RenderLayer::TerrainGround,
                                    0.0f,
                                    0.0f);
                    }
                }
            }

            // Render craggy rock cliffs cleanly overlapping the snow lip (zero sky seam!)
            if (is_drop_edge && !is_stairs_cell(tx, ty)) {
                const int cliff_rows =
                    !south_exists ? (cell.elevation + 2) : (cell.elevation - south_tier);
                for (int c = 0; c < cliff_rows; ++c) {
                    const assets::SpriteId cliff_id = ids_.cliff_face[(tx * 3 + c * 2) % 3];
                    push_sprite(cliff_id,
                                {wx, wy + kTileSize - 4.0f + static_cast<float>(c) * 16.0f, z},
                                render::RenderLayer::TerrainGround,
                                0.0f,
                                0.0f);
                }
            }

            // Pick warm firelit snow near hearth, continuous stone steps on stairways, else alpine snow
            const float dist_fire =
                math::Vec2{wx + 8.0f - fire_pos_.x, wy + 8.0f - fire_pos_.y}.length();
            if (is_stairs_cell(tx, ty)) {
                // Draw tall 16x24 stone stairs bridging cleanly across the +12px oblique tier drop
                push_sprite(ids_.stone_steps,
                            {wx, wy, z},
                            render::RenderLayer::TerrainGround,
                            0.0f,
                            0.0f);
                if (is_drop_edge) {
                    push_sprite(ids_.stone_steps,
                                {wx, wy + 10.0f, z},
                                render::RenderLayer::TerrainGround,
                                0.0f,
                                0.0f);
                }
            } else {
                assets::SpriteId tile_id =
                    ((tx * 3 + ty * 5) % 3 == 0) ? ids_.snow_top_1 : ids_.snow_top_0;
                if (cell.elevation == 1U && dist_fire < 52.0f) {
                    tile_id = ids_.snow_warm;
                }
                push_sprite(tile_id,
                            {wx, wy, z},
                            render::RenderLayer::TerrainGround,
                            0.0f,
                            0.0f);
            }
        }
    }

    // --- 2. Subtle Storytelling Details on the Snow ---
    // Single set of boot footprints leading up from the lower steps toward the fire!
    push_sprite(ids_.footprints, {140.0f, 260.0f, 0.0f}, render::RenderLayer::TerrainGround, 0.5f, 0.5f);
    push_sprite(ids_.footprints, {154.0f, 232.0f, 12.0f}, render::RenderLayer::TerrainGround, 0.5f, 0.5f);
    push_sprite(ids_.footprints, {172.0f, 212.0f, 12.0f}, render::RenderLayer::TerrainGround, 0.5f, 0.5f);

    // Dry winter sedge tufts & snow-capped boulders
    push_sprite(ids_.grass_tuft, {204.0f, 218.0f, 12.0f}, render::RenderLayer::World);
    push_sprite(ids_.grass_tuft, {244.0f, 224.0f, 12.0f}, render::RenderLayer::World);
    push_sprite(ids_.grass_tuft, {92.0f, 134.0f, 24.0f}, render::RenderLayer::World);
    push_sprite(ids_.grass_tuft, {56.0f, 270.0f, 0.0f}, render::RenderLayer::World);

    push_sprite(ids_.boulder_snow,
                {128.0f, 206.0f, 12.0f},
                render::RenderLayer::World,
                0.5f,
                1.0f,
                render::SpriteFlags::CastContactShadow,
                10.0f,
                4.0f);
    push_sprite(ids_.boulder_snow,
                {274.0f, 179.0f, 12.0f},
                render::RenderLayer::World,
                0.5f,
                1.0f,
                render::SpriteFlags::CastContactShadow,
                10.0f,
                4.0f,
                {1.0f, 1.0f, 1.0f, 1.0f},
                render::kEffectCrispPixel,
                4.0f); // Sorts cleanly behind seated Dhurwin

    // Stacked Shepherd Cairns ("The Hint") overlooking the valley on the eastern ridge
    push_sprite(ids_.cairn_small,
                {298.0f, 204.0f, 12.0f},
                render::RenderLayer::World,
                0.5f,
                1.0f,
                render::SpriteFlags::CastContactShadow,
                7.0f,
                3.0f);
    push_sprite(ids_.cairn_tall,
                {318.0f, 192.0f, 12.0f},
                render::RenderLayer::World,
                0.5f,
                1.0f,
                render::SpriteFlags::CastContactShadow,
                8.0f,
                3.0f);

    // Fallen cedar log bench beside the fire (sorts cleanly behind Henry)
    push_sprite(ids_.log_bench,
                {194.0f, 186.0f, 12.0f},
                render::RenderLayer::World,
                0.5f,
                1.0f,
                render::SpriteFlags::CastContactShadow,
                13.0f,
                4.0f,
                {1.0f, 1.0f, 1.0f, 1.0f},
                render::kEffectCrispPixel,
                3.0f);

    // --- 3. Snow-Laden Alpine Pine Trees (framing ridge like moodboard_03) ---
    struct PinePlacement {
        math::Vec3 pos;
        bool tall;
    };
    const std::array<PinePlacement, 8> pines{{
        {{36.0f, 134.0f, 24.0f}, true},
        {{136.0f, 130.0f, 24.0f}, false},
        {{224.0f, 162.0f, 12.0f}, true},
        {{266.0f, 162.0f, 12.0f}, false},
        {{76.0f, 206.0f, 12.0f}, true},
        {{26.0f, 256.0f, 0.0f}, true},
        {{206.0f, 286.0f, 0.0f}, true},
        {{304.0f, 288.0f, 0.0f}, false},
    }};
    for (const auto& p : pines) {
        push_sprite(p.tall ? ids_.pine_tall : ids_.pine_small,
                    p.pos,
                    render::RenderLayer::World,
                    0.5f,
                    1.0f,
                    render::SpriteFlags::CastContactShadow,
                    p.tall ? 12.0f : 9.0f,
                    4.0f);
    }

    // --- 4. Animated Campfire, Dhurwin Mulyall, and Playable Henry Dorian ---
    const int fire_frame = static_cast<int>(elapsed_sec_ * 8.0f) & 3;
    push_sprite(ids_.campfire[fire_frame],
                fire_pos_,
                render::RenderLayer::World,
                0.5f,
                0.85f,
                render::SpriteFlags::CastContactShadow,
                12.0f,
                5.0f);

    const int dhurwin_frame = static_cast<int>(elapsed_sec_ * 1.4f) & 1;
    push_sprite(dhurwin_frame == 0 ? ids_.dhurwin_sit_0 : ids_.dhurwin_sit_1,
                dhurwin_pos_,
                render::RenderLayer::World,
                0.5f,
                1.0f,
                render::SpriteFlags::CastContactShadow,
                9.0f,
                3.5f);

    assets::SpriteId henry_id = ids_.henry_idle_0;
    if (henry_climbing_) {
        henry_id = ids_.henry_climb;
    } else if (henry_moving_) {
        henry_id = (static_cast<int>(henry_anim_t_) & 1) == 0 ? ids_.henry_walk_0 : ids_.henry_walk_1;
    } else {
        henry_id = (static_cast<int>(henry_anim_t_) & 1) == 0 ? ids_.henry_idle_0 : ids_.henry_idle_1;
    }
    const std::uint8_t henry_flags =
        render::SpriteFlags::CastContactShadow |
        (henry_facing_left_ ? render::SpriteFlags::FlipX : render::SpriteFlags::None);
    push_sprite(henry_id,
                henry,
                render::RenderLayer::World,
                0.5f,
                1.0f,
                henry_flags,
                7.0f,
                3.0f);

    // --- 5. Pass 2 Diegetic Wax-Crayon & Pastel Elements ---
    // Campfire warm pastel halo
    push_sprite(ids_.fire_halo,
                {fire_pos_.x, fire_pos_.y - 4.0f, fire_pos_.z},
                render::RenderLayer::CrayonEmissive,
                0.5f,
                0.6f,
                render::SpriteFlags::None,
                0.0f,
                0.0f,
                {1.0f, 0.94f, 0.84f, 0.68f},
                render::kEffectCrayon);

    // Dhurwin's boiling pastel chalk halo
    push_sprite(ids_.dhurwin_aura,
                {dhurwin_pos_.x, dhurwin_pos_.y - 12.0f, dhurwin_pos_.z},
                render::RenderLayer::CrayonEmissive,
                0.5f,
                0.5f,
                render::SpriteFlags::None,
                0.0f,
                0.0f,
                {1.0f, 0.92f, 0.82f, 0.52f},
                render::kEffectCrayon);

    // "The Hint" hand-drawn chalk mark glowing beside the cairns
    push_sprite(ids_.hint_chalk,
                {310.0f, 174.0f, 12.0f},
                render::RenderLayer::CrayonEmissive,
                0.5f,
                0.5f,
                render::SpriteFlags::None,
                0.0f,
                0.0f,
                {1.0f, 0.95f, 0.80f, 0.92f},
                render::kEffectCrayon);

    // --- 6. Crisp Falling Snow & Rising Campfire Embers (Weather Layer) ---
    for (const auto& s : snow_) {
        push_sprite(s.large ? ids_.snowflake_lg : ids_.snowflake_sm,
                    {s.x + light.camera_pos.x, s.y + light.camera_pos.y, 0.0f},
                    render::RenderLayer::Weather,
                    0.5f,
                    0.5f,
                    render::SpriteFlags::None,
                    0.0f,
                    0.0f,
                    {1.0f, 1.0f, 1.0f, s.large ? 0.92f : 0.72f},
                    render::kEffectCrispPixel);
    }

    for (const auto& e : embers_) {
        const float fade = 1.0f - (e.life / std::max(e.max_life, 0.01f));
        push_sprite(ids_.ember_spark,
                    {e.x, e.y + fire_pos_.z, fire_pos_.z},
                    render::RenderLayer::Weather,
                    0.5f,
                    0.5f,
                    render::SpriteFlags::None,
                    0.0f,
                    0.0f,
                    {1.0f, 0.82f + 0.15f * fade, 0.55f, fade},
                    render::kEffectCrispPixel);
    }

    batch.build(light.camera_pos);
}

} // namespace dorian::game
