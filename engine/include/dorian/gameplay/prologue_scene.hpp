#pragma once

#include "dorian/gameplay/audio_cues.hpp"
#include "dorian/input/input_state.hpp"
#include "dorian/math/vec.hpp"
#include "dorian/narrative/narrative_state.hpp"
#include "dorian/physics/oblique_world.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>

namespace dorian::gameplay {

/// Headless simulation of Prologue ("The Monet Night") on a 640x320 moonlit gravel roadside.
class PrologueScene {
public:
    static constexpr float kWorldWidth = 640.0f;
    static constexpr float kWorldHeight = 320.0f;
    static constexpr int kTrunkItemsTotal = 3;
    static constexpr std::size_t kGuardrailCount = 5U;
    static constexpr std::size_t kBushCount = 8U;
    static constexpr std::size_t kMaxObstacles = 16U;

    PrologueScene();

    void attach_narrative(narrative::NarrativeState* shared) noexcept {
        external_narrative_ = shared;
    }

    void reset();
    GameplayAudioCues fixed_update(const input::InputState& input, float dt_sec);

    [[nodiscard]] math::Vec3 henry_pos() const noexcept { return henry_pos_; }
    [[nodiscard]] math::Vec3 henry_prev_pos() const noexcept { return henry_prev_; }
    [[nodiscard]] bool henry_facing_left() const noexcept { return henry_facing_left_; }
    [[nodiscard]] bool henry_moving() const noexcept { return henry_moving_; }
    [[nodiscard]] bool henry_crouching() const noexcept { return henry_crouching_; }
    [[nodiscard]] bool henry_breathing() const noexcept { return henry_breathing_; }
    [[nodiscard]] float henry_anim_t() const noexcept { return henry_anim_t_; }

    [[nodiscard]] math::Vec3 sedan_pos() const noexcept { return sedan_pos_; }
    [[nodiscard]] math::Vec3 front_tire_pos() const noexcept { return front_tire_pos_; }
    [[nodiscard]] math::Vec3 rear_tire_pos() const noexcept { return rear_tire_pos_; }
    [[nodiscard]] math::Vec3 trunk_pos() const noexcept { return trunk_pos_; }
    [[nodiscard]] math::Vec3 trunk_tools_pos() const noexcept { return trunk_tools_pos_; }
    [[nodiscard]] const std::array<math::Vec3, kGuardrailCount>& guardrails() const noexcept {
        return guardrails_;
    }
    [[nodiscard]] const std::array<math::Vec3, kBushCount>& bushes() const noexcept {
        return bushes_;
    }
    [[nodiscard]] std::span<const physics::SolidObstacle> active_obstacles() const noexcept {
        return std::span<const physics::SolidObstacle>(obstacles_.data(), obstacle_count_);
    }

    [[nodiscard]] bool inspected_front_tire() const noexcept { return inspected_front_tire_; }
    [[nodiscard]] bool inspected_rear_tire() const noexcept { return inspected_rear_tire_; }
    [[nodiscard]] bool both_tires_inspected() const noexcept {
        return inspected_front_tire_ && inspected_rear_tire_;
    }
    [[nodiscard]] bool monet_breath_done() const noexcept { return monet_breath_done_; }
    [[nodiscard]] bool trunk_open() const noexcept { return trunk_open_; }
    [[nodiscard]] int trunk_items_found() const noexcept { return trunk_items_found_; }
    [[nodiscard]] bool ambush_active() const noexcept { return ambush_active_; }
    [[nodiscard]] float blackout_fade() const noexcept { return blackout_fade_; }
    [[nodiscard]] bool completed() const noexcept { return completed_; }

    [[nodiscard]] float dread() const noexcept { return dread_; }
    [[nodiscard]] float elapsed_sec() const noexcept { return elapsed_sec_; }
    [[nodiscard]] bool journal_open() const noexcept { return journal_open_; }
    void set_journal_open(bool open) noexcept { journal_open_ = open; }

    [[nodiscard]] const narrative::NarrativeState& narrative() const noexcept {
        return external_narrative_ != nullptr ? *external_narrative_ : owned_narrative_;
    }

    [[nodiscard]] std::string_view active_speaker() const noexcept { return active_speaker_; }
    [[nodiscard]] std::string_view active_dialogue_line() const noexcept { return active_line_; }
    [[nodiscard]] std::string_view context_prompt() const noexcept { return context_prompt_; }

private:
    narrative::NarrativeState& active_narrative() noexcept {
        return external_narrative_ != nullptr ? *external_narrative_ : owned_narrative_;
    }

    void show_speech(std::string_view speaker, std::string_view line, float duration_sec) noexcept;
    void update_context_prompt() noexcept;
    void rebuild_obstacles() noexcept;

    narrative::NarrativeState owned_narrative_{};
    narrative::NarrativeState* external_narrative_{nullptr};

    math::Vec3 henry_prev_{};
    math::Vec3 henry_pos_{};
    bool henry_facing_left_{false};
    bool henry_moving_{false};
    bool henry_crouching_{false};
    bool henry_breathing_{false};
    float henry_anim_t_{0.0f};
    float step_timer_{0.0f};
    float crouch_timer_{0.0f};
    float breath_hold_sec_{0.0f};

    math::Vec3 sedan_pos_{320.0f, 224.0f, 0.0f};
    math::Vec3 front_tire_pos_{354.0f, 240.0f, 0.0f};
    math::Vec3 rear_tire_pos_{292.0f, 240.0f, 0.0f};
    math::Vec3 trunk_pos_{268.0f, 224.0f, 0.0f};
    math::Vec3 trunk_tools_pos_{258.0f, 246.0f, 0.0f};
    std::array<math::Vec3, kGuardrailCount> guardrails_{};
    std::array<math::Vec3, kBushCount> bushes_{};
    std::array<physics::SolidObstacle, kMaxObstacles> obstacles_{};
    std::size_t obstacle_count_{0U};

    bool inspected_front_tire_{false};
    bool inspected_rear_tire_{false};
    bool monet_breath_done_{false};
    bool trunk_open_{false};
    int trunk_items_found_{0};

    bool ambush_active_{false};
    float ambush_timer_{0.0f};
    float ambush_step_accum_{0.0f};
    bool impact_triggered_{false};
    float blackout_fade_{0.0f};
    bool completed_{false};

    float dread_{12.0f};
    float elapsed_sec_{0.0f};
    bool journal_open_{false};

    std::string active_speaker_;
    std::string active_line_;
    float speech_timer_{0.0f};
    std::string context_prompt_;
};

} // namespace dorian::gameplay
