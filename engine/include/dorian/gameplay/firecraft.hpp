#pragma once

namespace dorian::gameplay {

struct ForageInventory {
    int birch_bark{0};
    int deadfall_twigs{0};

    [[nodiscard]] constexpr bool has_tinder() const noexcept {
        return birch_bark >= 1 && deadfall_twigs >= 1;
    }

    void drop_loose_tinder() noexcept {
        birch_bark = 0;
        deadfall_twigs = 0;
    }
};

struct FirecraftState {
    static constexpr int kSparksRequired = 3;

    bool active{false};
    bool lit{false};
    bool failed_solo_attempt{false};
    int steady_sparks{0};
    float pulse_phase{0.0f};   // 0..1 repeating breath-and-spark cadence
    float cursor_pos{0.5f};    // 0..1 visual indicator on ember bar
    float target_half_width{0.16f};
};

struct FirecraftInput {
    bool deep_breath_held{false};
    bool dhurwin_guiding{false};
    bool solo_trembling_lock{false};
    bool strike_just_pressed{false};
    float warmth{50.0f};
    float dread{40.0f};
};

struct FirecraftStepResult {
    bool spark_hit{false};
    bool spark_missed{false};
    bool failed_trembling{false};
    bool ignited{false};
};

/// Begins a Breath-and-Spark firecraft attempt if Henry carries bark + twigs.
[[nodiscard]] bool begin_firecraft(FirecraftState& state, const ForageInventory& inv) noexcept;

/// Steps the diegetic Breath-and-Spark rhythm at 60 Hz.
[[nodiscard]] FirecraftStepResult step_firecraft(FirecraftState& state,
                                                 ForageInventory& inv,
                                                 const FirecraftInput& in,
                                                 float dt_sec) noexcept;

} // namespace dorian::gameplay
