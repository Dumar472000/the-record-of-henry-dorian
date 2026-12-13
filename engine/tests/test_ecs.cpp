#include "dorian/ecs/world.hpp"

#include <doctest/doctest.h>

namespace {
struct Position {
    float x{0.0f};
    float y{0.0f};
};

struct Warmth {
    float value{100.0f};
};

struct CampfireTag {};
} // namespace

TEST_CASE("World reuses destroyed entity slots with bumped generations to invalidate stale handles") {
    dorian::ecs::World world;

    const auto first = world.create();
    world.emplace<Position>(first, Position{10.0f, 20.0f});
    CHECK(world.alive(first));
    CHECK(world.alive_count() == 1);

    world.destroy(first);
    CHECK_FALSE(world.alive(first));
    CHECK(world.try_get<Position>(first) == nullptr);
    CHECK(world.alive_count() == 0);

    const auto recycled = world.create();
    CHECK(recycled.index == first.index);
    CHECK(recycled.generation > first.generation);
    CHECK_FALSE(world.alive(first));
    CHECK(world.alive(recycled));
    CHECK(world.try_get<Position>(recycled) == nullptr);
}

TEST_CASE("Sparse-set swap-and-pop removal preserves sibling component data and multi-component queries") {
    dorian::ecs::World world;

    const auto a = world.create();
    const auto b = world.create();
    const auto c = world.create();

    world.emplace<Position>(a, Position{1.0f, 2.0f});
    world.emplace<Warmth>(a, Warmth{80.0f});

    world.emplace<Position>(b, Position{3.0f, 4.0f});
    world.emplace<Warmth>(b, Warmth{50.0f});

    world.emplace<Position>(c, Position{5.0f, 6.0f});
    // c deliberately has no Warmth component

    world.destroy(a);

    CHECK(world.get<Position>(b).x == doctest::Approx(3.0f));
    CHECK(world.get<Position>(c).x == doctest::Approx(5.0f));

    int visited = 0;
    world.each<Position, Warmth>([&](dorian::ecs::EntityId id, Position& pos, Warmth& w) {
        CHECK(id == b);
        CHECK(pos.y == doctest::Approx(4.0f));
        w.value -= 10.0f;
        ++visited;
    });
    CHECK(visited == 1);
    CHECK(world.get<Warmth>(b).value == doctest::Approx(40.0f));
}

TEST_CASE("CommandBuffer safely defers structural destroys and component additions during iteration") {
    dorian::ecs::World world;
    dorian::ecs::CommandBuffer cmd;

    const auto e1 = world.create();
    const auto e2 = world.create();
    world.emplace<Warmth>(e1, Warmth{0.0f});
    world.emplace<Warmth>(e2, Warmth{75.0f});

    world.each<Warmth>([&](dorian::ecs::EntityId id, Warmth& w) {
        if (w.value <= 0.0f) {
            cmd.defer_destroy(id);
        } else {
            cmd.defer_emplace<CampfireTag>(id, CampfireTag{});
        }
    });

    // Nothing mutated until flush
    CHECK(world.alive(e1));
    CHECK_FALSE(world.has<CampfireTag>(e2));

    cmd.flush(world);

    CHECK_FALSE(world.alive(e1));
    CHECK(world.alive(e2));
    CHECK(world.has<CampfireTag>(e2));
    CHECK(cmd.empty());
}
