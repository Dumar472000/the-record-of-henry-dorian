#include "dorian/assets/sprite_atlas.hpp"
#include "dorian/render/sprite_batch.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <string>

TEST_CASE("SpriteAtlas parses pack_atlas manifest and resolves integer handles") {
    constexpr std::string_view kManifest = R"json({
        "atlasWidth": 128,
        "atlasHeight": 64,
        "sprites": {
            "henry_idle": { "x": 0, "y": 0, "w": 16, "h": 24, "u0": 0.0, "v0": 0.0, "u1": 0.125, "v1": 0.375 },
            "dhurwin_sit": { "x": 18, "y": 0, "w": 20, "h": 24, "u0": 0.140625, "v0": 0.0, "u1": 0.296875, "v1": 0.375 }
        }
    })json";

    std::string err;
    auto atlas = dorian::assets::SpriteAtlas::load_from_json(kManifest, err);
    REQUIRE_MESSAGE(atlas.has_value(), err);
    CHECK(atlas->atlas_width() == 128);
    CHECK(atlas->atlas_height() == 64);
    CHECK(atlas->count() == 2U);

    const auto henry_id = atlas->find("henry_idle");
    const auto dhurwin_id = atlas->find("dhurwin_sit");
    REQUIRE(henry_id != dorian::assets::kInvalidSprite);
    REQUIRE(dhurwin_id != dorian::assets::kInvalidSprite);
    CHECK(henry_id != dhurwin_id);
    CHECK(atlas->find("missing_sprite") == dorian::assets::kInvalidSprite);

    const auto& h = atlas->get(henry_id);
    CHECK(h.width == 16);
    CHECK(h.height == 24);
    CHECK(h.u1 == doctest::Approx(0.125f));
    CHECK(h.v1 == doctest::Approx(0.375f));
}

TEST_CASE("SpriteAtlas rejects malformed or out-of-bounds UV manifests") {
    std::string err;

    // Out-of-range UV (> 1.0) must be rejected at trust boundary
    constexpr std::string_view kBadUv = R"json({
        "atlasWidth": 64,
        "atlasHeight": 64,
        "sprites": {
            "bad": { "x": 0, "y": 0, "w": 16, "h": 16, "u0": 0.0, "v0": 0.0, "u1": 1.5, "v1": 0.25 }
        }
    })json";
    CHECK_FALSE(dorian::assets::SpriteAtlas::load_from_json(kBadUv, err).has_value());
    CHECK_FALSE(err.empty());

    // Zero atlas dimensions must be rejected
    constexpr std::string_view kZeroDim = R"json({
        "atlasWidth": 0,
        "atlasHeight": 64,
        "sprites": {}
    })json";
    CHECK_FALSE(dorian::assets::SpriteAtlas::load_from_json(kZeroDim, err).has_value());
}

TEST_CASE("SpriteBatchQueue sorts by oblique depth, snaps to integer pixels, and splits crayon pass") {
    dorian::render::SpriteBatchQueue batch;
    batch.reserve(16);

    const dorian::assets::SpriteRegion region{16, 24, 0.0f, 0.0f, 0.25f, 0.5f};

    // Push foreground entity (y=120) BEFORE background entity (y=80) to prove sorting
    dorian::render::SpriteDrawCommand front{};
    front.world_pos = {100.4f, 120.7f, 0.0f};
    front.region = region;
    front.layer = dorian::render::RenderLayer::World;
    front.tint = {0.9f, 0.5f, 0.4f, 1.0f};
    batch.push(front);

    dorian::render::SpriteDrawCommand back{};
    back.world_pos = {100.3f, 80.2f, 12.0f}; // Elevated ledge z=12 -> screenY = 68
    back.region = region;
    back.layer = dorian::render::RenderLayer::World;
    back.flags = dorian::render::SpriteFlags::FlipX | dorian::render::SpriteFlags::CastContactShadow;
    back.shadow_radius_x = 7.0f;
    back.shadow_radius_y = 3.0f;
    back.tint = {0.2f, 0.3f, 0.4f, 1.0f};
    batch.push(back);

    // Push a crayon/pastel aura sprite for Pass 2
    dorian::render::SpriteDrawCommand aura{};
    aura.world_pos = {150.0f, 90.0f, 12.0f};
    aura.region = region;
    aura.layer = dorian::render::RenderLayer::CrayonEmissive;
    aura.effect_tag = dorian::render::kEffectCrayon;
    batch.push(aura);

    const auto cap_before_v = batch.vertices().capacity();
    const auto cap_before_i = batch.indices().capacity();

    batch.build({0.25f, 0.35f});

    // Zero reallocation invariant inside build()
    CHECK(batch.vertices().capacity() == cap_before_v);
    CHECK(batch.indices().capacity() == cap_before_i);

    // 1 shadow + 2 world quads in world span; 1 crayon quad in crayon span
    const auto world_span = batch.world_span();
    const auto crayon_span = batch.crayon_span();
    REQUIRE(world_span.index_count == 18U); // 3 quads * 6 indices
    REQUIRE(crayon_span.index_count == 6U); // 1 quad * 6 indices
    CHECK(crayon_span.first_index == world_span.first_index + world_span.index_count);

    // Every emitted world vertex coordinate must be an exact integer pixel (zero mixels!)
    for (const auto& v : batch.vertices()) {
        CHECK(std::floor(v.x) == doctest::Approx(v.x));
        CHECK(std::floor(v.y) == doctest::Approx(v.y));
    }

    // Quad 0 is the ContactShadow (layer 1), Quad 1 is `back` (y=80), Quad 2 is `front` (y=120)
    const auto& shadow_v0 = batch.vertices()[0];
    const auto& back_v0 = batch.vertices()[4];
    const auto& front_v0 = batch.vertices()[8];
    CHECK(shadow_v0.effect_tag == doctest::Approx(dorian::render::kEffectContactShadow));
    CHECK(back_v0.r == doctest::Approx(0.2f));
    CHECK(front_v0.r == doctest::Approx(0.9f));
    // FlipX swaps u0 and u1 on `back`
    CHECK(back_v0.u == doctest::Approx(0.25f));
    CHECK(batch.vertices()[5].u == doctest::Approx(0.0f));
}

TEST_CASE("compute_integer_viewport guarantees crisp integer scaling centered in window") {
    // 960x540 -> exact 2x
    const auto vp2 = dorian::render::compute_integer_viewport(960, 540);
    CHECK(vp2.scale == 2);
    CHECK(vp2.x == 0);
    CHECK(vp2.y == 0);
    CHECK(vp2.width == 960);
    CHECK(vp2.height == 540);

    // 1280x720 -> cannot fit 3x (1440x810), so cleanly uses 2x (960x540) centered
    const auto vp720 = dorian::render::compute_integer_viewport(1280, 720);
    CHECK(vp720.scale == 2);
    CHECK(vp720.width == 960);
    CHECK(vp720.height == 540);
    CHECK(vp720.x == 160);
    CHECK(vp720.y == 90);

    // 1920x1080 -> exact 4x
    const auto vp1080 = dorian::render::compute_integer_viewport(1920, 1080);
    CHECK(vp1080.scale == 4);
    CHECK(vp1080.width == 1920);
    CHECK(vp1080.height == 1080);
}

TEST_CASE("SpriteBatchQueue push_ui_rect emits integer-snapped UI quads with zero reallocation") {
    dorian::render::SpriteBatchQueue batch;
    batch.reserve(32);

    const auto cap_v = batch.vertices().capacity();
    const auto cap_i = batch.indices().capacity();

    batch.push_ui_rect(12.3f, 24.7f, 40.0f, 10.0f, {0.9f, 0.8f, 0.7f, 1.0f});
    batch.push_ui_rect(100.0f, 200.0f, 6.0f, 1.0f, {0.2f, 0.3f, 0.4f, 0.8f});
    batch.build({55.5f, 33.2f}, 1.0f);

    CHECK(batch.vertices().capacity() == cap_v);
    CHECK(batch.indices().capacity() == cap_i);
    CHECK(batch.world_span().index_count == 0U);
    REQUIRE(batch.ui_span().index_count == 12U);
    CHECK(batch.ui_span().first_index == 0U);

    // UI rects stay unshifted in 480x270 screen space regardless of camera or snap scale
    const auto& v0 = batch.vertices()[0];
    const auto& v2 = batch.vertices()[2];
    CHECK(v0.x == doctest::Approx(12.0f));
    CHECK(v0.y == doctest::Approx(25.0f));
    CHECK(v2.x == doctest::Approx(52.0f));
    CHECK(v2.y == doctest::Approx(35.0f));
    CHECK(v0.effect_tag == doctest::Approx(dorian::render::kEffectSolidTint));
}

TEST_CASE("SpriteBatchQueue snap_scale eliminates moving-player diagonal sawtooth jitter") {
    dorian::render::SpriteBatchQueue batch;
    batch.reserve(16);

    const dorian::assets::SpriteRegion henry_region{24, 30, 0.0f, 0.0f, 0.25f, 0.5f};
    const dorian::assets::SpriteRegion tile_region{16, 16, 0.0f, 0.0f, 0.25f, 0.25f};
    constexpr float kScale = 4.0f; // 1920x1080 integer scale

    // Simulate Henry walking diagonally with a steady non-integer camera damping lag (+6.3, +4.7).
    // On a 1x target shifted by cam_frac, Henry sawtooth-vibrates +-1 logical px (4 monitor px);
    // at snap_scale=4, Henry's screen coords stay rock-solid within 0.25 logical px (<=1 monitor px)!
    float min_sx = 1e9f;
    float max_sx = -1e9f;
    float min_sy = 1e9f;
    float max_sy = -1e9f;

    for (int step = 0; step < 60; ++step) {
        const float t = static_cast<float>(step) * 0.22f;
        const dorian::math::Vec2 cam{100.0f + t, 80.0f + t};
        const dorian::math::Vec3 henry{cam.x + 246.3f, cam.y + 139.7f, 0.0f};

        batch.clear();
        // Adjacent stationary tiles must have zero hairline seam gaps at every fractional camera position
        dorian::render::SpriteDrawCommand tile0{};
        tile0.world_pos = {160.0f, 160.0f, 0.0f};
        tile0.region = tile_region;
        tile0.anchor_x = 0.0f;
        tile0.anchor_y = 0.0f;
        tile0.layer = dorian::render::RenderLayer::TerrainGround;
        batch.push(tile0);

        dorian::render::SpriteDrawCommand tile1 = tile0;
        tile1.world_pos.x = 176.0f;
        batch.push(tile1);

        dorian::render::SpriteDrawCommand player{};
        player.world_pos = henry;
        player.region = henry_region;
        player.anchor_x = 0.5f;
        player.anchor_y = 1.0f;
        player.layer = dorian::render::RenderLayer::World;
        batch.push(player);

        batch.build(cam, kScale);
        REQUIRE(batch.vertices().size() == 12U);

        // Tile 0 right edge must equal Tile 1 left edge identically (zero tile seams!)
        CHECK(batch.vertices()[1].x == doctest::Approx(batch.vertices()[4].x));
        // Player sprite width/height must stay exact logical integers (zero mixels!)
        const auto& p0 = batch.vertices()[8];
        const auto& p2 = batch.vertices()[10];
        CHECK((p2.x - p0.x) == doctest::Approx(24.0f));
        CHECK((p2.y - p0.y) == doctest::Approx(30.0f));

        min_sx = std::min(min_sx, p0.x);
        max_sx = std::max(max_sx, p0.x);
        min_sy = std::min(min_sy, p0.y);
        max_sy = std::max(max_sy, p0.y);
    }

    // Total variation across 60 diagonal steps must be literally ZERO (no sawtooth jitter!)
    CHECK((max_sx - min_sx) <= 0.001f);
    CHECK((max_sy - min_sy) <= 0.001f);
}
