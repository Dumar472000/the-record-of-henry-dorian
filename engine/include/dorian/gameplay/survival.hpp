#pragma once

#include "dorian/math/vec.hpp"

#include <cstdint>

namespace dorian::gameplay {

struct SurvivalTuning {
    float base_cold_drain{0.55f};
    float exposed_windchill_mult{2.2f};
    float deep_snow_cold_mult{1.4f};
    float bare_state_cold_mult{1.6f};
    float wraps_windchill_reduction{0.45f};
    float shelter_cold_mult{0.42f};
    float fire_warmth_rate{16.0f};

    float climb_stamina_drain{18.0f};
    float deep_snow_stamina_drain{7.0f};
    float idle_stamina_regen{22.0f};
    float walk_stamina_regen{10.0f};

    float hunger_drain{0.15f};
    float low_hunger_threshold{25.0f};
    float low_hunger_warmth_cap{65.0f};

    float isolation_dread_rate{1.15f};
    float deep_breath_dread_calm{18.0f};
    float fire_dread_calm{12.0f};
    float dhurwin_dread_calm{16.0f};

    float collapse_wake_warmth{38.0f};
    float collapse_wake_dread{42.0f};
    float collapse_tremor_sec{12.0f};
};

struct SurvivalState {
    float warmth{74.0f};
    float stamina{100.0f};
    float hunger{72.0f};
    float dread{26.0f};
    float frost_tremor_sec{0.0f};
    std::uint32_t collapse_count{0U};
    math::Vec3 last_shelter_pos{};
};

struct SurvivalContext {
    std::uint8_t tile_flags{0U};
    bool near_lit_fire{false};
    bool dhurwin_nearby{false};
    bool deep_breath_held{false};
    bool moving{false};
    bool climbing{false};
    bool bare_state{false};
    bool has_wraps{false};
};

struct SurvivalStepResult {
    bool collapsed{false};
    math::Vec3 respawn_pos{};
    bool shivering{false};
    bool low_warmth_frost{false};
    bool high_dread{false};
};

/// Deterministic 60 Hz survival math (True Frost rules, zero UI/SDL coupling).
[[nodiscard]] SurvivalStepResult step_survival(SurvivalState& state,
                                               const SurvivalContext& ctx,
                                               const SurvivalTuning& tuning,
                                               float dt_sec) noexcept;

} // namespace dorian::gameplay
