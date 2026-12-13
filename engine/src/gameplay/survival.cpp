#include "dorian/gameplay/survival.hpp"
#include "dorian/physics/oblique_world.hpp"

#include <algorithm>

namespace dorian::gameplay {

SurvivalStepResult step_survival(SurvivalState& state,
                                 const SurvivalContext& ctx,
                                 const SurvivalTuning& tuning,
                                 float dt_sec) noexcept {
    SurvivalStepResult res{};
    if (dt_sec <= 0.0f) {
        return res;
    }

    using physics::TileFlag;
    const bool exposed = physics::has_flag(ctx.tile_flags, TileFlag::ExposedRidge);
    const bool deep_snow = physics::has_flag(ctx.tile_flags, TileFlag::DeepSnow);
    const bool sheltered = physics::has_flag(ctx.tile_flags, TileFlag::Sheltered);

    if (state.frost_tremor_sec > 0.0f) {
        state.frost_tremor_sec = std::max(0.0f, state.frost_tremor_sec - dt_sec);
    }

    // 1. Hunger (steady slow drain, slightly higher during climbing)
    const float hunger_mult = ctx.climbing ? 1.8f : 1.0f;
    state.hunger = std::clamp(state.hunger - tuning.hunger_drain * hunger_mult * dt_sec, 0.0f, 100.0f);

    // 2. Warmth (recover near lit fire up to hunger-dependent cap, else cold drain)
    if (ctx.near_lit_fire) {
        const float max_warmth =
            (state.hunger < tuning.low_hunger_threshold) ? tuning.low_hunger_warmth_cap : 100.0f;
        if (state.warmth < max_warmth) {
            state.warmth = std::min(max_warmth, state.warmth + tuning.fire_warmth_rate * dt_sec);
        }
        state.frost_tremor_sec = std::max(0.0f, state.frost_tremor_sec - dt_sec * 2.5f);
    } else {
        float cold_mult = 1.0f;
        if (exposed) {
            float wind_mult = tuning.exposed_windchill_mult;
            if (ctx.has_wraps) {
                wind_mult *= (1.0f - tuning.wraps_windchill_reduction);
            }
            cold_mult *= wind_mult;
        }
        if (deep_snow) cold_mult *= tuning.deep_snow_cold_mult;
        if (ctx.bare_state) cold_mult *= tuning.bare_state_cold_mult;
        if (sheltered) cold_mult *= tuning.shelter_cold_mult;
        if (ctx.climbing) cold_mult *= 1.25f;
        state.warmth = std::clamp(state.warmth - tuning.base_cold_drain * cold_mult * dt_sec, 0.0f, 100.0f);
    }

    // 3. Stamina (drains on climbing & deep-snow trudging; recovers when still/walking)
    const float max_stamina = (state.hunger < tuning.low_hunger_threshold) ? 75.0f : 100.0f;
    if (ctx.climbing) {
        state.stamina = std::max(0.0f, state.stamina - tuning.climb_stamina_drain * dt_sec);
    } else if (ctx.moving && deep_snow) {
        state.stamina = std::max(0.0f, state.stamina - tuning.deep_snow_stamina_drain * dt_sec);
    } else {
        const float regen = ctx.moving ? tuning.walk_stamina_regen : tuning.idle_stamina_regen;
        state.stamina = std::min(max_stamina, state.stamina + regen * dt_sec);
    }

    // 4. Dread (climbs in isolation/exposure; calmed by DeepBreath, Firelight, and Dhurwin)
    float dread_delta = 0.0f;
    if (!ctx.near_lit_fire && !ctx.dhurwin_nearby) {
        dread_delta += tuning.isolation_dread_rate * (exposed ? 1.45f : 1.0f);
    }
    if (ctx.deep_breath_held) {
        dread_delta -= tuning.deep_breath_dread_calm;
    }
    if (ctx.near_lit_fire) {
        dread_delta -= tuning.fire_dread_calm;
    }
    if (ctx.dhurwin_nearby) {
        dread_delta -= tuning.dhurwin_dread_calm;
    }
    state.dread = std::clamp(state.dread + dread_delta * dt_sec, 0.0f, 100.0f);

    // 5. Fair Collapse (zero soft-locks: wakes at last shelter with Frost Tremor)
    if (state.warmth <= 0.0f || state.dread >= 100.0f) {
        ++state.collapse_count;
        state.warmth = tuning.collapse_wake_warmth;
        state.dread = tuning.collapse_wake_dread;
        state.stamina = 60.0f;
        state.frost_tremor_sec = tuning.collapse_tremor_sec;
        res.collapsed = true;
        res.respawn_pos = state.last_shelter_pos;
    }

    res.shivering = (state.warmth < 45.0f) || (state.frost_tremor_sec > 0.0f);
    res.low_warmth_frost = state.warmth < 35.0f;
    res.high_dread = state.dread > 50.0f;
    return res;
}

} // namespace dorian::gameplay
