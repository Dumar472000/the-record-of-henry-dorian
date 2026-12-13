#include "dorian/core/rng.hpp"
#include "dorian/math/vec.hpp"

#include <doctest/doctest.h>

TEST_CASE("SeededRng produces identical sequences for the same seed and diverges for different seeds") {
    dorian::core::SeededRng a(1898);
    dorian::core::SeededRng b(1898);
    dorian::core::SeededRng c(2026);

    bool any_diff_from_c = false;
    for (int i = 0; i < 16; ++i) {
        const auto va = a.next_u32();
        const auto vb = b.next_u32();
        const auto vc = c.next_u32();
        CHECK(va == vb);
        if (va != vc) {
            any_diff_from_c = true;
        }
    }
    CHECK(any_diff_from_c);
}

TEST_CASE("SeededRng restores exact stream from serialized state and respects bounds") {
    dorian::core::SeededRng rng(42);
    for (int i = 0; i < 5; ++i) {
        (void)rng.next_u32();
    }
    auto restored = dorian::core::SeededRng::from_state(rng.state(), rng.inc());

    for (int i = 0; i < 20; ++i) {
        CHECK(rng.next_u32() == restored.next_u32());
        const float f = rng.next_float();
        CHECK(f >= 0.0f);
        CHECK(f < 1.0f);
        (void)restored.next_float();

        const int roll = rng.range_int(-3, 5);
        CHECK(roll >= -3);
        CHECK(roll <= 5);
        (void)restored.range_int(-3, 5);
    }
}

TEST_CASE("Oblique projection lifts screenY by elevation z and Aabb2 detects overlap") {
    const dorian::math::Vec3 ledge_pos{100.0f, 80.0f, 16.0f};
    const auto screen = dorian::math::project_oblique(ledge_pos);
    CHECK(screen.x == doctest::Approx(100.0f));
    CHECK(screen.y == doctest::Approx(64.0f));

    const auto a = dorian::math::Aabb2::from_center({10.0f, 10.0f}, {5.0f, 5.0f});
    const auto b = dorian::math::Aabb2::from_center({18.0f, 10.0f}, {5.0f, 5.0f});
    const auto c = dorian::math::Aabb2::from_center({25.0f, 10.0f}, {5.0f, 5.0f});
    CHECK(a.overlaps(b));
    CHECK_FALSE(a.overlaps(c));
    CHECK(a.contains({12.0f, 14.0f}));
}
