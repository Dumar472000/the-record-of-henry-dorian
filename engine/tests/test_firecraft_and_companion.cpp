#include "dorian/gameplay/companion.hpp"
#include "dorian/gameplay/firecraft.hpp"

#include <doctest/doctest.h>

#include <cmath>

TEST_CASE("Firecraft fails when Henry is alone and trembling, then ignites with Dhurwin breath rhythm") {
    dorian::gameplay::ForageInventory inv{1, 1};
    dorian::gameplay::FirecraftState fire{};

    REQUIRE(dorian::gameplay::begin_firecraft(fire, inv));
    CHECK(fire.active);

    // Solo freezing attempt without DeepBreath fails due to trembling hands
    dorian::gameplay::FirecraftInput solo_panic{};
    solo_panic.deep_breath_held = false;
    solo_panic.dhurwin_guiding = false;
    solo_panic.strike_just_pressed = true;
    solo_panic.warmth = 32.0f;
    solo_panic.dread = 65.0f;

    const auto failed = dorian::gameplay::step_firecraft(fire, inv, solo_panic, 1.0f / 60.0f);
    CHECK(failed.failed_trembling);
    CHECK(fire.failed_solo_attempt);
    CHECK_FALSE(fire.lit);
    CHECK(inv.has_tinder()); // Tinder is NOT wasted on trembling fail

    // With Dhurwin guiding + DeepBreath held, 3 rhythmic taps on center peak ignite the fire
    REQUIRE(dorian::gameplay::begin_firecraft(fire, inv));
    dorian::gameplay::FirecraftInput guided{};
    guided.deep_breath_held = true;
    guided.dhurwin_guiding = true;
    guided.warmth = 40.0f;
    guided.dread = 20.0f;

    bool ignited = false;
    int taps = 0;
    for (int step = 0; step < 600 && !ignited; ++step) {
        guided.strike_just_pressed = false;
        (void)dorian::gameplay::step_firecraft(fire, inv, guided, 1.0f / 60.0f);
        if (std::fabs(fire.cursor_pos - 0.5f) < 0.06f && taps < 3 && (step % 20 == 0)) {
            guided.strike_just_pressed = true;
            const auto res = dorian::gameplay::step_firecraft(fire, inv, guided, 1.0f / 60.0f);
            if (res.spark_hit || res.ignited) {
                ++taps;
            }
            ignited = res.ignited;
        }
    }

    REQUIRE(ignited);
    CHECK(fire.lit);
    CHECK_FALSE(fire.active);
    CHECK(inv.birch_bark == 0);
    CHECK(inv.deadfall_twigs == 0);
}

TEST_CASE("Act I solo trembling lock prevents lighting sticks alone even while holding deep breath") {
    dorian::gameplay::ForageInventory inv{1, 1};
    dorian::gameplay::FirecraftState fire{};
    REQUIRE(dorian::gameplay::begin_firecraft(fire, inv));

    dorian::gameplay::FirecraftInput act1_attempt{};
    act1_attempt.deep_breath_held = true;
    act1_attempt.dhurwin_guiding = false;
    act1_attempt.solo_trembling_lock = true;
    act1_attempt.strike_just_pressed = true;
    act1_attempt.warmth = 68.0f;
    act1_attempt.dread = 18.0f;

    const auto res = dorian::gameplay::step_firecraft(fire, inv, act1_attempt, 1.0f / 60.0f);
    CHECK(res.failed_trembling);
    CHECK(fire.failed_solo_attempt);
    CHECK_FALSE(fire.lit);
    CHECK_FALSE(fire.active);
    CHECK(inv.has_tinder());
}

TEST_CASE("Hints unlock Dhurwin, Call Dhurwin gives contextual aid, and pastel dust fades in 3s") {
    dorian::gameplay::CompanionState comp{};
    comp.pos = {420.0f, 200.0f, 24.0f};
    comp.hints[0] = {0U, {180.0f, 340.0f, 12.0f}, false, false};
    comp.hints[1] = {1U, {310.0f, 260.0f, 24.0f}, false, true};
    comp.hints[2] = {2U, {390.0f, 210.0f, 24.0f}, false, true};

    const dorian::math::Vec3 fire_pos{460.0f, 210.0f, 24.0f};

    // Walking near Hint 0 discovers it and reveals Dhurwin waiting at the overlook
    const auto h0 = dorian::gameplay::step_companion(
        comp, {184.0f, 342.0f, 12.0f}, fire_pos, false, false, false, 1.0f / 60.0f);
    CHECK(h0.discovered_hint_id == 0);
    CHECK(comp.hints_discovered == 1);
    CHECK(comp.phase == dorian::gameplay::DhurwinPhase::WaitingAtOverlook);

    // Approaching Dhurwin transitions him to GuidingToShelter
    const auto met = dorian::gameplay::step_companion(
        comp, {408.0f, 202.0f, 24.0f}, fire_pos, true, false, false, 1.0f / 60.0f);
    CHECK(met.met_dhurwin);
    CHECK(comp.phase == dorian::gameplay::DhurwinPhase::GuidingToShelter);

    // Calling Dhurwin with tinder near the unlit fire pit steadies Henry's hands
    const auto call = dorian::gameplay::step_companion(
        comp, {450.0f, 212.0f, 24.0f}, fire_pos, true, false, true, 1.0f / 60.0f);
    CHECK(call.call_response == dorian::gameplay::CallDhurwinResponse::SteadyYourHands);
    CHECK(comp.call_ripple > 0.5f);

    // Moving Henry causes Dhurwin to follow and leave pastel dust motes that fade out after 3.0s
    for (int i = 0; i < 60; ++i) {
        (void)dorian::gameplay::step_companion(
            comp, {320.0f, 212.0f, 24.0f}, fire_pos, true, false, false, 1.0f / 60.0f);
    }
    int active_dust = 0;
    for (const auto& m : comp.dust_trail) {
        if (m.age_sec < dorian::gameplay::CompanionState::kDustLifetimeSec) {
            ++active_dust;
        }
    }
    CHECK(active_dust > 0);

    // Standing still beside Dhurwin for 3.5 seconds lets all pastel dust fade completely (Foreshadowing Matrix!)
    for (int i = 0; i < 210; ++i) {
        (void)dorian::gameplay::step_companion(
            comp, comp.pos, fire_pos, false, false, false, 1.0f / 60.0f);
    }
    int remaining_dust = 0;
    for (const auto& m : comp.dust_trail) {
        if (m.age_sec < dorian::gameplay::CompanionState::kDustLifetimeSec) {
            ++remaining_dust;
        }
    }
    CHECK(remaining_dust == 0);
}
