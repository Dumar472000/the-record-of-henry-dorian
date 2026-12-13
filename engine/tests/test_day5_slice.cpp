#include "dorian/gameplay/day5_slice.hpp"

#include <doctest/doctest.h>

#include <cmath>

namespace {

void walk_toward(dorian::gameplay::Day5Slice& slice,
                 dorian::input::InputState& input,
                 dorian::math::Vec2 target,
                 bool hold_climb,
                 int max_ticks = 900) {
    using dorian::input::Action;
    using dorian::input::action_bit;
    constexpr float kDt = 1.0f / 60.0f;

    for (int i = 0; i < max_ticks; ++i) {
        const auto pos = slice.henry_pos().xy();
        const auto d = target - pos;
        if (d.length() < 8.0f) {
            break;
        }
        dorian::input::ActionMask mask = 0U;
        if (d.x < -3.0f) mask |= action_bit(Action::MoveLeft);
        if (d.x > 3.0f) mask |= action_bit(Action::MoveRight);
        if (d.y < -3.0f) mask |= action_bit(Action::MoveUp);
        if (d.y > 3.0f) mask |= action_bit(Action::MoveDown);
        if (hold_climb) mask |= action_bit(Action::Climb);
        input.advance_frame(mask, kDt);
        (void)slice.fixed_update(input, kDt);
    }
}

} // namespace

TEST_CASE("Day5Slice headless playthrough: forage -> failed spark -> Hints -> Dhurwin -> lit fire -> Journal") {
    using dorian::input::Action;
    using dorian::input::action_bit;
    constexpr float kDt = 1.0f / 60.0f;

    dorian::gameplay::Day5Slice slice;
    dorian::input::InputState input;

    // Initial state: Act II Day 5, freezing hollow, 1 opening journal entry recorded
    CHECK(slice.narrative().act() == dorian::narrative::StoryAct::ActII_TheHint);
    CHECK(slice.narrative().journal().size() >= 1U);
    CHECK_FALSE(slice.firecraft().lit);

    // 1. Forage dry birch bark & deadfall twigs near the lower pine hollow
    const auto bark_pos = slice.pickups()[0].pos.xy();
    walk_toward(slice, input, bark_pos, true);
    input.advance_frame(action_bit(Action::Interact), kDt);
    const auto c_bark = slice.fixed_update(input, kDt);
    CHECK(c_bark.pickup);
    input.advance_frame(0U, kDt);
    (void)slice.fixed_update(input, kDt);

    const auto twig_pos = slice.pickups()[1].pos.xy();
    walk_toward(slice, input, twig_pos, true);
    input.advance_frame(action_bit(Action::Interact), kDt);
    (void)slice.fixed_update(input, kDt);
    input.advance_frame(0U, kDt);
    (void)slice.fixed_update(input, kDt);
    REQUIRE(slice.inventory().has_tinder());

    // 2. Discover Hint #0 (chalked pine stump) and climb toward Dhurwin on the ridge
    const auto hint0 = slice.companion().hints[0].pos.xy();
    walk_toward(slice, input, hint0, true);
    CHECK(slice.companion().hints_discovered >= 1);
    CHECK(slice.companion().phase == dorian::gameplay::DhurwinPhase::WaitingAtOverlook);

    // 3. Approach Dhurwin at the pine overlook and call him
    walk_toward(slice, input, slice.companion().pos.xy(), true);
    CHECK(slice.companion().phase == dorian::gameplay::DhurwinPhase::GuidingToShelter);

    input.advance_frame(action_bit(Action::CallDhurwin), kDt);
    const auto c_call = slice.fixed_update(input, kDt);
    CHECK(c_call.dhurwin_chime);
    input.advance_frame(0U, kDt);
    (void)slice.fixed_update(input, kDt);

    // 4. Walk to the sheltered stone fire pit and light fire together using Breath-and-Spark rhythm
    walk_toward(slice, input, slice.fire_pos().xy() + dorian::math::Vec2{-18.0f, 8.0f}, true);

    // Begin firecraft
    input.advance_frame(action_bit(Action::Interact), kDt);
    (void)slice.fixed_update(input, kDt);
    REQUIRE(slice.firecraft().active);

    // Hold DeepBreath and strike 3 times when ember cursor crosses center window
    bool ignited = false;
    int cooldown = 0;
    for (int t = 0; t < 600 && !ignited; ++t) {
        dorian::input::ActionMask mask = action_bit(Action::DeepBreath);
        if (cooldown == 0 && std::fabs(slice.firecraft().cursor_pos - 0.5f) < 0.08f) {
            mask |= action_bit(Action::Interact);
            cooldown = 16;
        } else if (cooldown > 0) {
            --cooldown;
        }
        input.advance_frame(mask, kDt);
        const auto cues = slice.fixed_update(input, kDt);
        ignited = cues.fire_ignited || slice.firecraft().lit;
    }

    REQUIRE(ignited);
    CHECK(slice.firecraft().lit);
    CHECK(slice.narrative().get_flag("day5_first_fire_lit"));
    CHECK(slice.narrative().has_journal_entry("day5_first_fire"));
    CHECK(slice.narrative().journal().size() >= 3U);
}

TEST_CASE("Day5Slice collapse replenishes hollow tinder (zero soft-lock) and movement cancels firecraft") {
    using dorian::input::Action;
    using dorian::input::action_bit;
    constexpr float kDt = 1.0f / 60.0f;

    dorian::gameplay::Day5Slice slice;
    dorian::input::InputState input;

    // Collect lower-hollow bark & twigs
    walk_toward(slice, input, slice.pickups()[0].pos.xy(), true);
    input.advance_frame(action_bit(Action::Interact), kDt);
    (void)slice.fixed_update(input, kDt);
    input.advance_frame(0U, kDt);
    (void)slice.fixed_update(input, kDt);

    walk_toward(slice, input, slice.pickups()[1].pos.xy(), true);
    input.advance_frame(action_bit(Action::Interact), kDt);
    (void)slice.fixed_update(input, kDt);
    input.advance_frame(0U, kDt);
    (void)slice.fixed_update(input, kDt);
    REQUIRE(slice.inventory().has_tinder());
    REQUIRE(slice.pickups()[0].collected);
    REQUIRE(slice.pickups()[1].collected);

    // Cross the pine switchback & fallen log bridge up to the sheltered fire pit
    walk_toward(slice, input, {290.0f, 352.0f}, true);
    walk_toward(slice, input, {368.0f, 348.0f}, true);
    walk_toward(slice, input, slice.fire_pos().xy() + dorian::math::Vec2{-18.0f, 8.0f}, true);
    input.advance_frame(action_bit(Action::Interact), kDt);
    (void)slice.fixed_update(input, kDt);
    REQUIRE(slice.firecraft().active);

    input.advance_frame(action_bit(Action::MoveLeft), kDt);
    (void)slice.fixed_update(input, kDt);
    CHECK_FALSE(slice.firecraft().active);
    CHECK(slice.inventory().has_tinder());

    // Force hypothermia collapse before lighting fire -> loose tinder drops, hollow pickups replenish!
    slice.survival().warmth = 0.01f;
    bool collapsed = false;
    for (int i = 0; i < 60 && !collapsed; ++i) {
        input.advance_frame(0U, kDt);
        const auto cues = slice.fixed_update(input, kDt);
        collapsed = cues.collapse_thud;
    }
    REQUIRE(collapsed);
    CHECK_FALSE(slice.inventory().has_tinder());
    CHECK_FALSE(slice.pickups()[0].collected);
    CHECK_FALSE(slice.pickups()[1].collected);
    CHECK(slice.collapse_fade() > 0.5f);
}

TEST_CASE("Day5Slice solid obstacles: Henry cannot clip through windbreak, trees, boulders, or firepit") {
    using dorian::input::Action;
    using dorian::input::action_bit;
    constexpr float kDt = 1.0f / 60.0f;

    dorian::gameplay::Day5Slice slice;
    dorian::input::InputState input;

    // All 18 pines + 6 boulders + windbreak + firepit + 3 hints + raven must be solid
    REQUIRE(slice.active_obstacles().size() >= 30U);

    // Henry spawn and collapse shelter spawn must start outside every obstacle
    const dorian::math::Vec2 henry_half{5.0f, 4.0f};
    CHECK_FALSE(dorian::physics::footprint_overlaps_obstacle(
        slice.henry_pos().xy(), henry_half, 0U, slice.active_obstacles()));
    CHECK_FALSE(dorian::physics::footprint_overlaps_obstacle(
        slice.shelter_spawn_pos().xy(), henry_half, 0U, slice.active_obstacles()));

    // Walking directly north-west into the fallen spruce windbreak must NEVER clip inside it
    for (int i = 0; i < 90; ++i) {
        input.advance_frame(action_bit(Action::MoveUp) | action_bit(Action::MoveLeft), kDt);
        (void)slice.fixed_update(input, kDt);
        const auto tier = slice.grid().sample_world(slice.henry_pos().xy()).elevation;
        REQUIRE_FALSE(dorian::physics::footprint_overlaps_obstacle(
            slice.henry_pos().xy(), henry_half, tier, slice.active_obstacles()));
    }

    // Walking straight into the stone firepit on Tier 2 must NEVER clip inside the fire ring
    walk_toward(slice, input, slice.fire_pos().xy(), true, 1200);
    const auto fire_dist = (slice.henry_pos().xy() - slice.fire_pos().xy()).length();
    CHECK(fire_dist >= 8.0f);
    const auto tier2 = slice.grid().sample_world(slice.henry_pos().xy()).elevation;
    CHECK_FALSE(dorian::physics::footprint_overlaps_obstacle(
        slice.henry_pos().xy(), henry_half, tier2, slice.active_obstacles()));
}
