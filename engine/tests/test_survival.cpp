#include "dorian/gameplay/survival.hpp"
#include "dorian/physics/oblique_world.hpp"

#include <doctest/doctest.h>

TEST_CASE("Exposed ridge windchill drains warmth faster than sheltered snow and fire recovers it") {
    using dorian::gameplay::SurvivalContext;
    using dorian::gameplay::SurvivalState;
    using dorian::gameplay::SurvivalTuning;
    using dorian::physics::TileFlag;

    const SurvivalTuning tuning{};
    SurvivalState exposed{};
    SurvivalState sheltered{};
    exposed.warmth = 80.0f;
    sheltered.warmth = 80.0f;

    SurvivalContext ctx_exposed{};
    ctx_exposed.tile_flags = static_cast<std::uint8_t>(TileFlag::ExposedRidge);
    SurvivalContext ctx_sheltered{};
    ctx_sheltered.tile_flags = static_cast<std::uint8_t>(TileFlag::Sheltered);

    for (int i = 0; i < 600; ++i) { // 10 seconds at 60 Hz
        (void)dorian::gameplay::step_survival(exposed, ctx_exposed, tuning, 1.0f / 60.0f);
        (void)dorian::gameplay::step_survival(sheltered, ctx_sheltered, tuning, 1.0f / 60.0f);
    }

    CHECK(exposed.warmth < 70.0f);
    CHECK(exposed.warmth < sheltered.warmth);

    // Sitting beside a lit campfire recovers warmth, capped when Hunger < 25
    exposed.hunger = 18.0f;
    exposed.warmth = 40.0f;
    SurvivalContext ctx_fire{};
    ctx_fire.near_lit_fire = true;
    for (int i = 0; i < 600; ++i) {
        (void)dorian::gameplay::step_survival(exposed, ctx_fire, tuning, 1.0f / 60.0f);
    }
    CHECK(exposed.warmth == doctest::Approx(tuning.low_hunger_warmth_cap));
}

TEST_CASE("DeepBreath and Dhurwin calm Dread while collapse safely wakes Henry at last shelter") {
    using dorian::gameplay::SurvivalContext;
    using dorian::gameplay::SurvivalState;
    using dorian::gameplay::SurvivalTuning;
    using dorian::physics::TileFlag;

    const SurvivalTuning tuning{};
    SurvivalState state{};
    state.dread = 70.0f;
    state.warmth = 60.0f;
    state.last_shelter_pos = {120.0f, 240.0f, 12.0f};

    // Holding DeepBreath calms Dread substantially
    SurvivalContext breathe{};
    breathe.deep_breath_held = true;
    for (int i = 0; i < 120; ++i) { // 2 seconds
        (void)dorian::gameplay::step_survival(state, breathe, tuning, 1.0f / 60.0f);
    }
    CHECK(state.dread < 45.0f);

    // Dropping warmth to zero triggers a fair non-soft-locking collapse at last shelter
    state.warmth = 1.0f;
    SurvivalContext freeze{};
    freeze.tile_flags = static_cast<std::uint8_t>(TileFlag::ExposedRidge);
    dorian::gameplay::SurvivalStepResult last{};
    bool collapsed_any = false;
    for (int i = 0; i < 180 && !collapsed_any; ++i) {
        last = dorian::gameplay::step_survival(state, freeze, tuning, 1.0f / 60.0f);
        collapsed_any = last.collapsed;
    }

    REQUIRE(collapsed_any);
    CHECK(state.collapse_count == 1U);
    CHECK(last.respawn_pos.x == doctest::Approx(120.0f));
    CHECK(last.respawn_pos.y == doctest::Approx(240.0f));
    CHECK(state.warmth == doctest::Approx(tuning.collapse_wake_warmth));
    CHECK(state.frost_tremor_sec > 0.0f);
}

TEST_CASE("Act I bare state accelerates cold drain by 1.6x and makeshift wraps cut exposed windchill by 45%") {
    using dorian::gameplay::SurvivalContext;
    using dorian::gameplay::SurvivalState;
    using dorian::gameplay::SurvivalTuning;
    using dorian::physics::TileFlag;

    const SurvivalTuning tuning{};
    SurvivalState normal{};
    SurvivalState bare{};
    SurvivalState exposed_unwrapped{};
    SurvivalState exposed_wrapped{};
    normal.warmth = 80.0f;
    bare.warmth = 80.0f;
    exposed_unwrapped.warmth = 80.0f;
    exposed_wrapped.warmth = 80.0f;

    SurvivalContext ctx_normal{};
    SurvivalContext ctx_bare{};
    ctx_bare.bare_state = true;

    SurvivalContext ctx_exposed{};
    ctx_exposed.tile_flags = static_cast<std::uint8_t>(TileFlag::ExposedRidge);
    SurvivalContext ctx_wrapped = ctx_exposed;
    ctx_wrapped.has_wraps = true;

    for (int i = 0; i < 600; ++i) { // 10 seconds at 60 Hz
        (void)dorian::gameplay::step_survival(normal, ctx_normal, tuning, 1.0f / 60.0f);
        (void)dorian::gameplay::step_survival(bare, ctx_bare, tuning, 1.0f / 60.0f);
        (void)dorian::gameplay::step_survival(exposed_unwrapped, ctx_exposed, tuning, 1.0f / 60.0f);
        (void)dorian::gameplay::step_survival(exposed_wrapped, ctx_wrapped, tuning, 1.0f / 60.0f);
    }

    const float normal_loss = 80.0f - normal.warmth;
    const float bare_loss = 80.0f - bare.warmth;
    CHECK(bare_loss == doctest::Approx(normal_loss * tuning.bare_state_cold_mult).epsilon(0.02f));

    const float unwrapped_loss = 80.0f - exposed_unwrapped.warmth;
    const float wrapped_loss = 80.0f - exposed_wrapped.warmth;
    CHECK(wrapped_loss == doctest::Approx(unwrapped_loss * (1.0f - tuning.wraps_windchill_reduction)).epsilon(0.02f));
    CHECK(wrapped_loss > normal_loss);
}
