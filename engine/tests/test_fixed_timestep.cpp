#include "dorian/core/fixed_timestep.hpp"

#include <doctest/doctest.h>

#include <limits>

TEST_CASE("FixedTimestep executes exact 60Hz ticks and retains remainder alpha") {
    dorian::core::FixedTimestep step(1.0 / 60.0);

    // Half a tick produces zero simulation steps and ~0.5 interpolation alpha
    CHECK(step.advance(0.5 / 60.0) == 0);
    CHECK(step.interpolation_alpha() == doctest::Approx(0.5).epsilon(1e-6));

    // Another full tick pushes accumulator to 1.5 ticks -> 1 step, 0.5 remainder
    CHECK(step.advance(1.0 / 60.0) == 1);
    CHECK(step.total_ticks() == 1);
    CHECK(step.interpolation_alpha() == doctest::Approx(0.5).epsilon(1e-6));
}

TEST_CASE("FixedTimestep clamps lag spikes to prevent spiral of death") {
    dorian::core::FixedTimestep step(1.0 / 60.0, 0.25);

    // A 2.0-second freeze is clamped to 0.25s = 15 ticks at 60Hz (not 120 ticks)
    const auto ticks = step.advance(2.0);
    CHECK(ticks == 15);
    CHECK(step.total_ticks() == 15);
}

TEST_CASE("FixedTimestep ignores zero, negative, and NaN/Inf frame deltas safely") {
    dorian::core::FixedTimestep step(1.0 / 60.0);

    CHECK(step.advance(0.0) == 0);
    CHECK(step.advance(-0.1) == 0);
    CHECK(step.advance(std::numeric_limits<double>::quiet_NaN()) == 0);
    CHECK(step.advance(std::numeric_limits<double>::infinity()) == 0);
    CHECK(step.total_ticks() == 0);
    CHECK(step.interpolation_alpha() == doctest::Approx(0.0));
}
