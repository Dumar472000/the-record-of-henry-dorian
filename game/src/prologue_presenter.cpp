#include "prologue_presenter.hpp"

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
        out_error = "ProloguePresenter missing sprite: " + std::string(name);
        return false;
    }
    return true;
}

} // namespace

bool ProloguePresenter::init(const assets::SpriteAtlas& atlas, std::string& out_error) {
    if (!req_sprite(atlas, "henry_night_idle", ids_.henry_idle, out_error)) return false;
    if (!req_sprite(atlas, "henry_night_walk_0", ids_.henry_walk_0, out_error)) return false;
    if (!req_sprite(atlas, "henry_night_walk_1", ids_.henry_walk_1, out_error)) return false;
    if (!req_sprite(atlas, "henry_night_crouch", ids_.henry_crouch, out_error)) return false;
    if (!req_sprite(atlas, "henry_night_breath", ids_.henry_breath, out_error)) return false;

    if (!req_sprite(atlas, "sedan_closed", ids_.sedan_closed, out_error)) return false;
    if (!req_sprite(atlas, "sedan_open_trunk", ids_.sedan_open_trunk, out_error)) return false;
    if (!req_sprite(atlas, "road_guardrail", ids_.road_guardrail, out_error)) return false;
    if (!req_sprite(atlas, "scrub_bush", ids_.scrub_bush, out_error)) return false;
    if (!req_sprite(atlas, "trunk_tools", ids_.trunk_tools, out_error)) return false;

    if (!req_sprite(atlas, "road_gravel_0", ids_.road_gravel_0, out_error)) return false;
    if (!req_sprite(atlas, "road_gravel_1", ids_.road_gravel_1, out_error)) return false;
    if (!req_sprite(atlas, "road_shoulder_n", ids_.road_shoulder_n, out_error)) return false;
    if (!req_sprite(atlas, "road_shoulder_s", ids_.road_shoulder_s, out_error)) return false;
    if (!req_sprite(atlas, "road_dash", ids_.road_dash, out_error)) return false;
    if (!req_sprite(atlas, "verge_plain_0", ids_.verge_plain_0, out_error)) return false;
    if (!req_sprite(atlas, "verge_plain_1", ids_.verge_plain_1, out_error)) return false;
    if (!req_sprite(atlas, "headlight_cone", ids_.headlight_cone, out_error)) return false;
    if (!req_sprite(atlas, "mist_wisp", ids_.mist_wisp, out_error)) return false;
    if (!req_sprite(atlas, "moon_mote", ids_.moon_mote, out_error)) return false;

    for (auto& m : mist_) {
        m.x = rng_.range_float(0.0f, gameplay::PrologueScene::kWorldWidth);
        m.y = rng_.range_float(148.0f, 206.0f);
        m.vx = rng_.range_float(-10.0f, -4.0f);
    }
    for (auto& p : motes_) {
        p.x = rng_.range_float(0.0f, static_cast<float>(render::kInternalWidth));
        p.y = rng_.range_float(20.0f, static_cast<float>(render::kInternalHeight));
        p.vx = rng_.range_float(-6.0f, -2.0f);
        p.vy = rng_.range_float(-2.0f, 3.0f);
    }

    return true;
}

void ProloguePresenter::reset_visuals() noexcept {
    camera_initialized_ = false;
}

math::Vec2 ProloguePresenter::compute_camera(const gameplay::PrologueScene& scene,
                                             float alpha) const noexcept {
    const math::Vec3 henry = math::lerp(scene.henry_prev_pos(), scene.henry_pos(), alpha);
    const float target_x =
        std::clamp(henry.x - static_cast<float>(render::kInternalWidth) * 0.5f,
                   0.0f,
                   gameplay::PrologueScene::kWorldWidth - static_cast<float>(render::kInternalWidth));
    // Frame the Monet sky across the upper half and the moonlit gravel road across the lower half
    constexpr float target_y = 48.0f;
    return {target_x, target_y};
}

void ProloguePresenter::update_visuals(const gameplay::PrologueScene& scene,
                                       float dt_sec,
                                       float alpha) noexcept {
    const math::Vec2 target = compute_camera(scene, alpha);
    if (!camera_initialized_) {
        camera_pos_ = target;
        camera_initialized_ = true;
        for (auto& p : motes_) {
            p.x = camera_pos_.x + rng_.range_float(-12.0f, static_cast<float>(render::kInternalWidth) + 12.0f);
            p.y = camera_pos_.y + rng_.range_float(16.0f, static_cast<float>(render::kInternalHeight) + 8.0f);
        }
    } else {
        const float k = 1.0f - std::exp(-10.0f * std::max(0.0f, dt_sec));
        camera_pos_ = math::lerp(camera_pos_, target, k);
    }

    for (auto& m : mist_) {
        m.x += m.vx * dt_sec;
        if (m.x < -32.0f) {
            m.x = gameplay::PrologueScene::kWorldWidth + 24.0f;
        }
    }
    const float min_x = camera_pos_.x - 12.0f;
    const float min_y = camera_pos_.y + 12.0f;
    constexpr float kSpanW = static_cast<float>(render::kInternalWidth) + 24.0f;
    constexpr float kSpanH = static_cast<float>(render::kInternalHeight);
    for (auto& p : motes_) {
        p.x += p.vx * dt_sec;
        p.y += (p.vy + std::sin(scene.elapsed_sec() * 1.1f + p.x * 0.04f) * 2.0f) * dt_sec;
        if (p.x < min_x) {
            p.x += kSpanW * std::ceil((min_x - p.x) / kSpanW);
        } else if (p.x >= min_x + kSpanW) {
            p.x -= kSpanW * std::ceil((p.x - (min_x + kSpanW)) / kSpanW);
        }
        if (p.y < min_y) {
            p.y += kSpanH * std::ceil((min_y - p.y) / kSpanH);
        } else if (p.y >= min_y + kSpanH) {
            p.y -= kSpanH * std::ceil((p.y - (min_y + kSpanH)) / kSpanH);
        }
    }
}

void ProloguePresenter::sync_frame_params(const gameplay::PrologueScene& scene,
                                          render::FrameParams& params,
                                          float alpha,
                                          float transition_fade) const noexcept {
    const math::Vec2 cam = camera_initialized_ ? camera_pos_ : compute_camera(scene, alpha);
    const math::Vec2 cam_int{std::floor(cam.x), std::floor(cam.y)};
    const math::Vec2 cam_frac{cam.x - cam_int.x, cam.y - cam_int.y};

    params.time_sec = scene.elapsed_sec();
    params.camera_pos = cam;
    params.camera_frac = scene.journal_open() ? math::Vec2{0.0f, 0.0f} : cam_frac;
    params.palette = render::ActPalette::PrologueMonet;

    // Zero warm fire/Dhurwin pastel bleed in the Prologue (pure Monet nocturne reality)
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
        params.warmth = 92.0f; // Cold night air, but no Act I frost-edge crystals yet
        params.dread = scene.dread();
        // Keep collapse_fade driven only by scene manager fade-in if needed; ambush blackout uses midnight ink
        params.collapse_fade = transition_fade * 0.35f;
    }
}

void ProloguePresenter::build_batch(const gameplay::PrologueScene& scene,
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

    // --- 1. Moonlit Gravel Highway & Misty Plain Verge (frustum-culled + 1-tile overscan) ---
    constexpr int kTileCols = 40;
    const int min_tx = std::max(-1, static_cast<int>(std::floor(cam.x / 16.0f)) - 1);
    const int max_tx = std::min(kTileCols, static_cast<int>(std::floor((cam.x + render::kInternalWidth) / 16.0f)) + 2);
    for (int tx = min_tx; tx <= max_tx; ++tx) {
        const float wx = static_cast<float>(tx) * 16.0f;
        const int ptx = (tx < 0) ? 0 : tx;

        // North plain verge strip (dissolving cleanly into the Monet watercolor horizon)
        push_sprite(((ptx % 3) == 0) ? ids_.verge_plain_1 : ids_.verge_plain_0,
                    {wx, 176.0f, 0.0f},
                    render::RenderLayer::TerrainGround,
                    0.0f,
                    0.0f,
                    render::SpriteFlags::None,
                    0.0f,
                    0.0f,
                    {1.0f, 1.0f, 1.0f, 0.85f});
        // North gravel shoulder
        push_sprite(ids_.road_shoulder_n,
                    {wx, 192.0f, 0.0f},
                    render::RenderLayer::TerrainGround,
                    0.0f,
                    0.0f);
        // Damp gravel road lanes (4 rows = 64px wide)
        for (int row = 0; row < 4; ++row) {
            const float wy = 208.0f + static_cast<float>(row) * 16.0f;
            const bool sheen = ((ptx + row * 3) % 5) == 0;
            push_sprite(sheen ? ids_.road_gravel_1 : ids_.road_gravel_0,
                        {wx, wy, 0.0f},
                        render::RenderLayer::TerrainGround,
                        0.0f,
                        0.0f);
        }
        // Dashed moonlit center line
        if ((ptx % 3) != 0) {
            push_sprite(ids_.road_dash,
                        {wx, 232.0f, 0.0f},
                        render::RenderLayer::TerrainGround,
                        0.0f,
                        0.0f,
                        render::SpriteFlags::None,
                        0.0f,
                        0.0f,
                        {1.0f, 1.0f, 1.0f, 0.80f});
        }
        // South shoulder & dark foreground verge
        push_sprite(ids_.road_shoulder_s,
                    {wx, 272.0f, 0.0f},
                    render::RenderLayer::TerrainGround,
                    0.0f,
                    0.0f);
        for (int row = 0; row < 3; ++row) {
            push_sprite(((ptx + row) % 2 == 0) ? ids_.verge_plain_0 : ids_.verge_plain_1,
                        {wx, 288.0f + static_cast<float>(row) * 16.0f, 0.0f},
                        render::RenderLayer::TerrainGround,
                        0.0f,
                        0.0f);
        }
    }

    // Drifting low mist wisps along the plain horizon
    for (const auto& m : mist_) {
        push_sprite(ids_.mist_wisp,
                    {m.x, m.y, 0.0f},
                    render::RenderLayer::TerrainGround,
                    0.5f,
                    0.5f,
                    render::SpriteFlags::None,
                    0.0f,
                    0.0f,
                    {0.88f, 0.94f, 1.0f, 0.45f});
    }

    // --- 2. Roadside Guardrails & Wind-Bent Scrub Bushes (single source of truth from PrologueScene) ---
    for (const auto& g : scene.guardrails()) {
        push_sprite(ids_.road_guardrail,
                    g,
                    render::RenderLayer::World,
                    0.5f,
                    0.94f,
                    render::SpriteFlags::CastContactShadow,
                    14.0f,
                    4.0f);
    }

    for (const auto& b : scene.bushes()) {
        push_sprite(ids_.scrub_bush,
                    b,
                    render::RenderLayer::World,
                    0.5f,
                    0.92f,
                    render::SpriteFlags::CastContactShadow,
                    12.0f,
                    4.0f);
    }

    // --- 3. Sabotaged Sedan (Two Slashed Flat Tires) + Headlight Cone + Trunk Tools ---
    const math::Vec3 car = scene.sedan_pos();
    // Soft diamond-moonlight headlight cone projecting onto the damp gravel ahead
    push_sprite(ids_.headlight_cone,
                {car.x + 62.0f, car.y - 6.0f, 0.0f},
                render::RenderLayer::TerrainGround,
                0.5f,
                0.5f,
                render::SpriteFlags::None,
                0.0f,
                0.0f,
                {0.92f, 0.96f, 1.0f, 0.42f});

    push_sprite(scene.trunk_open() ? ids_.sedan_open_trunk : ids_.sedan_closed,
                car,
                render::RenderLayer::World,
                0.5f,
                0.86f,
                render::SpriteFlags::CastContactShadow,
                34.0f,
                10.0f,
                {1.0f, 1.0f, 1.0f, 1.0f},
                render::kEffectCrispPixel,
                -4.0f);

    if (scene.trunk_items_found() > 0) {
        push_sprite(ids_.trunk_tools,
                    scene.trunk_tools_pos(),
                    render::RenderLayer::World,
                    0.5f,
                    0.90f,
                    render::SpriteFlags::CastContactShadow,
                    14.0f,
                    5.0f);
    }

    // --- 4. Playable Henry Dorian (City Coat) ---
    math::Vec3 henry = math::lerp(scene.henry_prev_pos(), scene.henry_pos(), alpha);
    assets::SpriteId h_id = ids_.henry_idle;
    if (scene.henry_breathing()) {
        h_id = ids_.henry_breath;
    } else if (scene.henry_crouching()) {
        h_id = ids_.henry_crouch;
    } else if (scene.henry_moving()) {
        const int stride = static_cast<int>(scene.henry_anim_t()) & 1;
        h_id = (stride == 0) ? ids_.henry_walk_0 : ids_.henry_walk_1;
        henry.z += (stride == 1) ? 1.0f : 0.0f;
    }
    const std::uint8_t h_flags =
        render::SpriteFlags::CastContactShadow |
        (scene.henry_facing_left() ? render::SpriteFlags::FlipX : render::SpriteFlags::None);
    push_sprite(h_id, henry, render::RenderLayer::World, 0.5f, 0.96f, h_flags, 8.0f, 3.5f);

    // --- 5. Subtle World-Space Drifting Moonlit Mist Motes (zero sawtooth camera jitter!) ---
    for (const auto& p : motes_) {
        push_sprite(ids_.moon_mote,
                    {p.x, p.y, 0.0f},
                    render::RenderLayer::Weather,
                    0.5f,
                    0.5f,
                    render::SpriteFlags::None,
                    0.0f,
                    0.0f,
                    {0.85f, 0.92f, 0.98f, 0.55f});
    }

    // --- 6. Diegetic Pixel UI ---
    if (!scene.active_dialogue_line().empty()) {
        render::pixel_ui::push_dialogue_slip(
            batch, scene.active_speaker(), scene.active_dialogue_line());
    }
    if (!scene.context_prompt().empty()) {
        render::pixel_ui::push_context_prompt(batch, scene.context_prompt());
    }

    // Prussian Midnight (#181C32) sudden impact blackout veil (never pure #000000!)
    if (scene.blackout_fade() > 0.01f) {
        render::pixel_ui::push_rect(
            batch,
            0.0f,
            0.0f,
            static_cast<float>(render::kInternalWidth),
            static_cast<float>(render::kInternalHeight),
            {24.0f / 255.0f, 28.0f / 255.0f, 50.0f / 255.0f, scene.blackout_fade()});
    }

    const float pad = static_cast<float>(render::kOverscanPad);
    batch.build(cam_int, {pad, pad});
}

} // namespace dorian::game
