#include "dorian/gameplay/firecraft.hpp"

#include <algorithm>
#include <cmath>

namespace dorian::gameplay {

namespace {
constexpr float kTwoPi = 6.28318530718f;
} // namespace

bool begin_firecraft(FirecraftState& state, const ForageInventory& inv) noexcept {
    if (state.lit || !inv.has_tinder()) {
        return false;
    }
    state.active = true;
    state.steady_sparks = 0;
    state.pulse_phase = 0.0f;
    state.cursor_pos = 0.5f;
    return true;
}

FirecraftStepResult step_firecraft(FirecraftState& state,
                                   ForageInventory& inv,
                                   const FirecraftInput& in,
                                   float dt_sec) noexcept {
    FirecraftStepResult res{};
    if (!state.active || state.lit || dt_sec <= 0.0f) {
        return res;
    }

    // Cadence slows calmly when Dhurwin guides Henry's breathing
    const float cadence_hz = in.dhurwin_guiding ? 0.85f : (in.deep_breath_held ? 1.05f : 1.55f);
    state.pulse_phase += dt_sec * cadence_hz;
    if (state.pulse_phase >= 1.0f) {
        state.pulse_phase -= std::floor(state.pulse_phase);
    }

    const bool trembling_alone =
        in.solo_trembling_lock ||
        (!in.dhurwin_guiding && (!in.deep_breath_held || in.warmth < 42.0f || in.dread > 38.0f));

    const float base_wave = 0.5f + 0.42f * std::sin(state.pulse_phase * kTwoPi);
    const float jitter =
        trembling_alone ? (0.18f * std::sin(state.pulse_phase * kTwoPi * 7.3f)) : 0.0f;
    state.cursor_pos = std::clamp(base_wave + jitter, 0.0f, 1.0f);
    state.target_half_width = in.dhurwin_guiding ? 0.22f : (in.deep_breath_held ? 0.14f : 0.06f);

    if (in.strike_just_pressed) {
        if (trembling_alone) {
            state.failed_solo_attempt = true;
            state.steady_sparks = 0;
            state.active = false;
            res.failed_trembling = true;
            return res;
        }

        if (std::fabs(state.cursor_pos - 0.5f) <= state.target_half_width) {
            ++state.steady_sparks;
            if (state.steady_sparks >= FirecraftState::kSparksRequired) {
                inv.birch_bark = std::max(0, inv.birch_bark - 1);
                inv.deadfall_twigs = std::max(0, inv.deadfall_twigs - 1);
                state.lit = true;
                state.active = false;
                res.ignited = true;
            } else {
                res.spark_hit = true;
            }
        } else {
            state.steady_sparks = std::max(0, state.steady_sparks - 1);
            res.spark_missed = true;
        }
    }

    return res;
}

} // namespace dorian::gameplay
