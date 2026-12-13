#include "dorian/physics/oblique_world.hpp"

#include <doctest/doctest.h>

TEST_CASE("Oblique movement blocks steep +2 cliffs while allowing clean axis sliding") {
    dorian::physics::ElevationGrid grid(4, 4, 16.0f, 12.0f);
    // Column x=2 is a sheer tier-2 cliff wall
    for (int y = 0; y < 4; ++y) {
        grid.set_tile(2, y, 2U);
    }

    dorian::physics::ObliqueMoveRequest req{};
    req.position = {24.0f, 24.0f, 0.0f}; // Tile (1, 1)
    req.half_extents = {4.0f, 4.0f};
    req.delta_xy = {12.0f, 6.0f}; // Pushing diagonally into cliff at x=32
    req.climb_requested = true;
    req.has_stamina = true;

    const auto res = dorian::physics::move_with_elevation(grid, req);
    CHECK(res.blocked_x);
    CHECK_FALSE(res.blocked_y);
    CHECK(res.position.x == doctest::Approx(24.0f));
    CHECK(res.position.y == doctest::Approx(30.0f));
    CHECK(res.elevation_tier == 0U);
}

TEST_CASE("Oblique +1 ledge requires climb input and stamina, then lifts elevation z") {
    dorian::physics::ElevationGrid grid(4, 4, 16.0f, 12.0f);
    grid.set_tile(2, 1, 1U, static_cast<std::uint8_t>(dorian::physics::TileFlag::ExposedRidge));

    dorian::physics::ObliqueMoveRequest req{};
    req.position = {26.0f, 24.0f, 0.0f}; // Tile (1, 1), right next to tier-1 ledge at x=32
    req.half_extents = {4.0f, 4.0f};
    req.delta_xy = {12.0f, 0.0f};

    // Walking without climb input stops at the ledge
    req.climb_requested = false;
    req.has_stamina = true;
    const auto walked = dorian::physics::move_with_elevation(grid, req);
    CHECK(walked.blocked_x);
    CHECK_FALSE(walked.climbed);
    CHECK(walked.elevation_tier == 0U);

    // Exhausted Henry cannot climb even when holding climb
    req.climb_requested = true;
    req.has_stamina = false;
    const auto exhausted = dorian::physics::move_with_elevation(grid, req);
    CHECK(exhausted.blocked_x);
    CHECK_FALSE(exhausted.climbed);

    // With climb + stamina, Henry clambers onto tier 1 (z = 12px) on the exposed ridge
    req.climb_requested = true;
    req.has_stamina = true;
    const auto climbed = dorian::physics::move_with_elevation(grid, req);
    CHECK_FALSE(climbed.blocked_x);
    CHECK(climbed.climbed);
    CHECK(climbed.elevation_tier == 1U);
    CHECK(climbed.position.z == doctest::Approx(12.0f));
    CHECK(dorian::physics::has_flag(climbed.resting_flags,
                                    dorian::physics::TileFlag::ExposedRidge));
}

TEST_CASE("Stepping off an elevated terrace drops cleanly to the lower z tier") {
    dorian::physics::ElevationGrid grid(4, 4, 16.0f, 12.0f);
    grid.set_tile(1, 1, 2U);
    grid.set_tile(2, 1, 0U, static_cast<std::uint8_t>(dorian::physics::TileFlag::DeepSnow));

    dorian::physics::ObliqueMoveRequest req{};
    req.position = {26.0f, 24.0f, 24.0f};
    req.half_extents = {4.0f, 4.0f};
    req.delta_xy = {12.0f, 0.0f};

    const auto res = dorian::physics::move_with_elevation(grid, req);
    CHECK_FALSE(res.blocked_x);
    CHECK(res.descended);
    CHECK(res.elevation_tier == 0U);
    CHECK(res.position.z == doctest::Approx(0.0f));
    CHECK(dorian::physics::has_flag(res.resting_flags, dorian::physics::TileFlag::DeepSnow));
}

TEST_CASE("SpatialHash2D returns only entities within requested radius") {
    dorian::physics::SpatialHash2D hash(32.0f);
    const dorian::ecs::EntityId near_fire{1, 1};
    const dorian::ecs::EntityId far_raven{2, 1};

    hash.insert(near_fire, {20.0f, 20.0f});
    hash.insert(far_raven, {140.0f, 140.0f});

    std::vector<dorian::ecs::EntityId> hits;
    hash.query_radius({16.0f, 16.0f}, 24.0f, hits);
    REQUIRE(hits.size() == 1);
    CHECK(hits[0] == near_fire);
}

TEST_CASE("Diagonal movement cannot climb a sheer +2 cliff after stepping down on X") {
    // Layout:
    // (0,0)=tier 2  (1,0)=tier 0
    // (0,1)=tier 2  (1,1)=tier 2  <-- sheer +2 cliff south of (1,0)
    dorian::physics::ElevationGrid grid(3, 3, 16.0f, 12.0f);
    grid.set_tile(0, 0, 2U);
    grid.set_tile(1, 0, 0U);
    grid.set_tile(0, 1, 2U);
    grid.set_tile(1, 1, 2U);

    dorian::physics::ObliqueMoveRequest req{};
    req.position = {10.0f, 10.0f, 24.0f}; // Center in (0,0) tier 2
    req.half_extents = {3.0f, 3.0f};
    req.delta_xy = {12.0f, 12.0f}; // X drops to (1,0) tier 0; Y must NOT teleport up to (1,1) tier 2!
    req.climb_requested = true;
    req.has_stamina = true;

    const auto res = dorian::physics::move_with_elevation(grid, req);
    CHECK_FALSE(res.blocked_x);
    CHECK(res.blocked_y);
    CHECK(res.elevation_tier == 0U);
    CHECK(res.descended);
}

TEST_CASE("Zero-extent point collider still collides cleanly on exact tile boundaries") {
    dorian::physics::ElevationGrid grid(3, 3, 16.0f, 12.0f);
    grid.set_tile(1, 1, 0U, static_cast<std::uint8_t>(dorian::physics::TileFlag::Blocked));

    dorian::physics::ObliqueMoveRequest req{};
    req.position = {8.0f, 16.0f, 0.0f};
    req.half_extents = {0.0f, 0.0f};
    req.delta_xy = {8.0f, 0.0f}; // Lands exactly at (16.0, 16.0) on blocked tile (1,1)

    const auto res = dorian::physics::move_with_elevation(grid, req);
    CHECK(res.blocked_x);
}
