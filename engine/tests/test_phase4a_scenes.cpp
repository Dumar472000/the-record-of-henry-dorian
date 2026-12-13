#include "dorian/gameplay/act1_hollow_scene.hpp"
#include "dorian/gameplay/prologue_scene.hpp"
#include "dorian/gameplay/scene_manager.hpp"

#include <doctest/doctest.h>

namespace {

using dorian::input::Action;
using dorian::input::ActionMask;
using dorian::input::action_bit;
using dorian::input::InputState;

constexpr float kDt = 1.0f / 60.0f;

template <typename SceneT>
void walk_to_xy(SceneT& scene, InputState& input, dorian::math::Vec2 target, int max_ticks = 900) {
    for (int i = 0; i < max_ticks; ++i) {
        const auto d = target - scene.henry_pos().xy();
        if (d.length() < 9.0f) {
            break;
        }
        ActionMask mask = action_bit(Action::Climb);
        if (d.x < -3.0f) mask |= action_bit(Action::MoveLeft);
        if (d.x > 3.0f) mask |= action_bit(Action::MoveRight);
        if (d.y < -3.0f) mask |= action_bit(Action::MoveUp);
        if (d.y > 3.0f) mask |= action_bit(Action::MoveDown);
        input.advance_frame(mask, kDt);
        (void)scene.fixed_update(input, kDt);
    }
}

template <typename SceneT>
dorian::gameplay::GameplayAudioCues press_interact(SceneT& scene, InputState& input) {
    input.advance_frame(action_bit(Action::Interact), kDt);
    const auto cues = scene.fixed_update(input, kDt);
    input.advance_frame(0U, kDt);
    (void)scene.fixed_update(input, kDt);
    return cues;
}

} // namespace

TEST_CASE("Prologue: inspect two slashed tires, take Monet deep breath, rummage trunk, and blackout on ambush") {
    dorian::gameplay::PrologueScene prologue;
    InputState input;

    CHECK_FALSE(prologue.both_tires_inspected());
    CHECK_FALSE(prologue.trunk_open());
    CHECK_FALSE(prologue.completed());

    // 1. Inspect rear & front slashed tires
    walk_to_xy(prologue, input, prologue.rear_tire_pos().xy());
    (void)press_interact(prologue, input);
    CHECK(prologue.inspected_rear_tire());

    walk_to_xy(prologue, input, prologue.front_tire_pos().xy());
    (void)press_interact(prologue, input);
    CHECK(prologue.inspected_front_tire());
    CHECK(prologue.both_tires_inspected());
    CHECK(prologue.narrative().get_flag("prologue_inspected_both_tires"));

    // 2. Hold Deep Breath under the Monet sky -> calms dread & logs first Journal entry
    for (int i = 0; i < 70; ++i) {
        input.advance_frame(action_bit(Action::DeepBreath), kDt);
        (void)prologue.fixed_update(input, kDt);
    }
    CHECK(prologue.monet_breath_done());
    CHECK(prologue.narrative().has_journal_entry("prologue_monet_night"));

    // 3. Rummage messy trunk for spare, lug wrench, and scissor jack -> triggers ambush
    walk_to_xy(prologue, input, prologue.trunk_pos().xy());
    const auto r1 = press_interact(prologue, input);
    CHECK(r1.trunk_rummage);
    CHECK(prologue.trunk_open());
    CHECK(prologue.trunk_items_found() == 1);

    (void)press_interact(prologue, input);
    CHECK(prologue.trunk_items_found() == 2);

    (void)press_interact(prologue, input);
    CHECK(prologue.trunk_items_found() == 3);
    CHECK(prologue.ambush_active());

    // 4. Rapid approaching footsteps -> dread surge -> sudden impact blackout -> completed
    bool heard_steps = false;
    bool heard_impact = false;
    for (int i = 0; i < 240 && !prologue.completed(); ++i) {
        input.advance_frame(0U, kDt);
        const auto cues = prologue.fixed_update(input, kDt);
        heard_steps = heard_steps || cues.approaching_footsteps;
        heard_impact = heard_impact || cues.impact_blackout;
    }

    CHECK(heard_steps);
    CHECK(heard_impact);
    CHECK(prologue.blackout_fade() >= 0.99f);
    CHECK(prologue.completed());
}

TEST_CASE("Act I Hollow: raven wake-up in bare state, wraps, crimson rabbit, failed solo fire, and Days 2-4 shelter") {
    dorian::gameplay::Act1HollowScene hollow;
    InputState input;

    CHECK(hollow.bare_state());
    CHECK_FALSE(hollow.has_wraps());
    CHECK_FALSE(hollow.ravens_scattered());

    // First tick fires CAW! CAW!! wake beat and records ravens journal entry
    input.advance_frame(0U, kDt);
    const auto wake_cues = hollow.fixed_update(input, kDt);
    CHECK(wake_cues.raven_caw);
    CHECK(hollow.narrative().has_journal_entry("act1_ravens"));

    // Pressing Call Dhurwin in Act I does nothing (Dhurwin hasn't appeared yet)
    input.advance_frame(action_bit(Action::CallDhurwin), kDt);
    const auto no_dhurwin = hollow.fixed_update(input, kDt);
    CHECK_FALSE(no_dhurwin.dhurwin_chime);

    // Moving scatters the pecking ravens
    walk_to_xy(hollow, input, hollow.wraps_pos().xy());
    CHECK(hollow.ravens_scattered());

    // 1. Scavenge makeshift wraps -> leaves bare state
    const auto wrap_cues = press_interact(hollow, input);
    CHECK(wrap_cues.pickup);
    CHECK(hollow.has_wraps());
    CHECK_FALSE(hollow.bare_state());
    CHECK(hollow.narrative().has_journal_entry("act1_wraps"));

    // 2. Follow crimson blood trail up stepped snow terraces to injured snow rabbit
    hollow.survival().hunger = 45.0f;
    walk_to_xy(hollow, input, {368.0f, 412.0f});
    walk_to_xy(hollow, input, {368.0f, 320.0f}); // climb Tier 0 -> Tier 1 stairs
    walk_to_xy(hollow, input, {560.0f, 290.0f});
    walk_to_xy(hollow, input, {560.0f, 224.0f}); // climb Tier 1 -> Tier 2 stairs
    walk_to_xy(hollow, input, hollow.rabbit_pos().xy() + dorian::math::Vec2{-16.0f, 10.0f});
    CHECK(hollow.saw_blood_trail());

    const auto rabbit_cues = press_interact(hollow, input);
    CHECK(rabbit_cues.rabbit_rustle);
    CHECK(hollow.rabbit_harvested());
    CHECK(hollow.survival().hunger > 70.0f);
    CHECK(hollow.narrative().has_journal_entry("act1_crimson_rabbit"));

    // 3. Gather cold twigs and attempt solo firecraft -> trembling hands fail
    walk_to_xy(hollow, input, {560.0f, 290.0f});
    walk_to_xy(hollow, input, {368.0f, 320.0f});
    walk_to_xy(hollow, input, {368.0f, 412.0f});
    walk_to_xy(hollow, input, hollow.twigs()[0].pos.xy());
    (void)press_interact(hollow, input);
    walk_to_xy(hollow, input, hollow.firepit_pos().xy() + dorian::math::Vec2{-18.0f, 8.0f});
    (void)press_interact(hollow, input); // begin firecraft
    REQUIRE(hollow.firecraft().active);

    // Strike flint (even holding DeepBreath!) -> guaranteed solo trembling failure in Act I
    input.advance_frame(action_bit(Action::DeepBreath) | action_bit(Action::Interact), kDt);
    const auto fail_cues = hollow.fixed_update(input, kDt);
    CHECK(fail_cues.flint_fail);
    CHECK(hollow.failed_fire_attempted());
    CHECK_FALSE(hollow.firecraft().lit);
    CHECK(hollow.narrative().has_journal_entry("act1_cold_flint"));
    CHECK(hollow.ready_for_shelter_end());

    // 4. Huddle at fallen spruce shelter -> quiet Days 2-4 parchment cards -> completed
    walk_to_xy(hollow, input, hollow.shelter_pos().xy());
    (void)press_interact(hollow, input);
    CHECK(hollow.shelter_montage_active());
    CHECK(hollow.day_card_index() == 1);

    for (int i = 0; i < 600 && !hollow.completed(); ++i) {
        input.advance_frame(0U, kDt);
        (void)hollow.fixed_update(input, kDt);
    }
    CHECK(hollow.completed());
}

TEST_CASE("SceneManager transitions Prologue -> Act I -> Act II while preserving shared Journal and flags") {
    dorian::gameplay::SceneManager mgr;
    InputState input;

    CHECK(mgr.active_scene() == dorian::gameplay::SceneId::PrologueMonetNight);
    CHECK(mgr.narrative().act() == dorian::narrative::StoryAct::Prologue);

    // Complete Prologue directly via gameplay inputs
    walk_to_xy(mgr.prologue(), input, mgr.prologue().rear_tire_pos().xy());
    (void)press_interact(mgr.prologue(), input);
    walk_to_xy(mgr.prologue(), input, mgr.prologue().front_tire_pos().xy());
    (void)press_interact(mgr.prologue(), input);
    for (int i = 0; i < 70; ++i) {
        input.advance_frame(action_bit(Action::DeepBreath), kDt);
        (void)mgr.fixed_update(input, kDt);
    }
    walk_to_xy(mgr.prologue(), input, mgr.prologue().trunk_pos().xy());
    (void)press_interact(mgr.prologue(), input);
    (void)press_interact(mgr.prologue(), input);
    (void)press_interact(mgr.prologue(), input);

    bool transitioned_to_act1 = false;
    for (int i = 0; i < 360 && !transitioned_to_act1; ++i) {
        input.advance_frame(0U, kDt);
        (void)mgr.fixed_update(input, kDt);
        if (mgr.scene_changed_this_tick() &&
            mgr.active_scene() == dorian::gameplay::SceneId::Act1HollowRavens) {
            transitioned_to_act1 = true;
        }
    }

    REQUIRE(transitioned_to_act1);
    CHECK(mgr.narrative().act() == dorian::narrative::StoryAct::ActI_WhiteExpanse);
    // Prologue Journal entry persists seamlessly into Act I!
    CHECK(mgr.narrative().has_journal_entry("prologue_monet_night"));
    CHECK(mgr.act1().narrative().has_journal_entry("prologue_monet_night"));

    // Stepping Act I logs act1_ravens into the same shared NarrativeState
    input.advance_frame(0U, kDt);
    (void)mgr.fixed_update(input, kDt);
    CHECK(mgr.narrative().has_journal_entry("act1_ravens"));

    // Jumping to Act II (Day 5) preserves Prologue & Act I entries alongside Day 5 entries
    mgr.jump_to_scene(dorian::gameplay::SceneId::Act2Day5Hint);
    CHECK(mgr.active_scene() == dorian::gameplay::SceneId::Act2Day5Hint);
    CHECK(mgr.narrative().act() == dorian::narrative::StoryAct::ActII_TheHint);
    CHECK(mgr.day5().narrative().has_journal_entry("prologue_monet_night"));
    CHECK(mgr.day5().narrative().has_journal_entry("act1_ravens"));
    CHECK(mgr.day5().narrative().has_journal_entry("day5_morning"));
}

TEST_CASE("Prologue and Act I obstacles are 100% solid and non-clippable") {
    const dorian::math::Vec2 henry_half{5.0f, 4.0f};
    InputState input;

    // 1. Prologue: sedan + 5 guardrails + 8 bushes (+ dynamic trunk tools)
    dorian::gameplay::PrologueScene prologue;
    REQUIRE(prologue.active_obstacles().size() >= 14U);
    CHECK_FALSE(dorian::physics::footprint_overlaps_obstacle(
        prologue.henry_pos().xy(), henry_half, 0U, prologue.active_obstacles()));

    // Try pushing straight north into the sedan body -> must stay outside sedan collider
    for (int i = 0; i < 90; ++i) {
        input.advance_frame(action_bit(Action::MoveUp) | action_bit(Action::MoveLeft), kDt);
        (void)prologue.fixed_update(input, kDt);
        REQUIRE_FALSE(dorian::physics::footprint_overlaps_obstacle(
            prologue.henry_pos().xy(), henry_half, 0U, prologue.active_obstacles()));
    }

    // Try walking straight north into a roadside guardrail -> never clips
    walk_to_xy(prologue, input, prologue.guardrails()[0].xy(), 400);
    CHECK_FALSE(dorian::physics::footprint_overlaps_obstacle(
        prologue.henry_pos().xy(), henry_half, 0U, prologue.active_obstacles()));

    // 2. Act I: fallen spruce + firepit + rabbit burrow + 12 crags + wraps + grounded ravens
    dorian::gameplay::Act1HollowScene hollow;
    REQUIRE(hollow.active_obstacles().size() >= 16U);
    CHECK_FALSE(dorian::physics::footprint_overlaps_obstacle(
        hollow.henry_pos().xy(), henry_half, 0U, hollow.active_obstacles()));
    CHECK_FALSE(dorian::physics::footprint_overlaps_obstacle(
        hollow.shelter_spawn_pos().xy(), henry_half, 0U, hollow.active_obstacles()));

    // Try walking straight into the fallen spruce and cold firepit -> never clips
    walk_to_xy(hollow, input, hollow.shelter_pos().xy(), 300);
    CHECK_FALSE(dorian::physics::footprint_overlaps_obstacle(
        hollow.henry_pos().xy(), henry_half, 0U, hollow.active_obstacles()));
    CHECK((hollow.henry_pos().xy() - hollow.shelter_pos().xy()).length() >= 8.0f);

    walk_to_xy(hollow, input, hollow.firepit_pos().xy(), 300);
    CHECK_FALSE(dorian::physics::footprint_overlaps_obstacle(
        hollow.henry_pos().xy(), henry_half, 0U, hollow.active_obstacles()));
    CHECK((hollow.henry_pos().xy() - hollow.firepit_pos().xy()).length() >= 7.0f);
}
