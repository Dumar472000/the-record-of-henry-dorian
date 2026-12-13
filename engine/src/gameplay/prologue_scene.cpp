#include "dorian/gameplay/prologue_scene.hpp"

#include <algorithm>
#include <cmath>

namespace dorian::gameplay {

namespace {

float dist_xy(math::Vec3 a, math::Vec3 b) noexcept {
    return (a.xy() - b.xy()).length();
}

} // namespace

PrologueScene::PrologueScene() {
    reset();
}

void PrologueScene::reset() {
    if (external_narrative_ == nullptr) {
        owned_narrative_ = narrative::NarrativeState{};
    }
    active_narrative().set_act(narrative::StoryAct::Prologue);

    henry_pos_ = {346.0f, 256.0f, 0.0f};
    henry_prev_ = henry_pos_;
    henry_facing_left_ = true;
    henry_moving_ = false;
    henry_crouching_ = false;
    henry_breathing_ = false;
    henry_anim_t_ = 0.0f;
    step_timer_ = 0.0f;
    crouch_timer_ = 0.0f;
    breath_hold_sec_ = 0.0f;

    inspected_front_tire_ = false;
    inspected_rear_tire_ = false;
    monet_breath_done_ = false;
    trunk_open_ = false;
    trunk_items_found_ = 0;

    ambush_active_ = false;
    ambush_timer_ = 0.0f;
    ambush_step_accum_ = 0.0f;
    impact_triggered_ = false;
    blackout_fade_ = 0.0f;
    completed_ = false;

    dread_ = 12.0f;
    elapsed_sec_ = 0.0f;
    journal_open_ = false;

    active_speaker_.reserve(32U);
    active_line_.reserve(160U);
    context_prompt_.reserve(96U);

    guardrails_ = {{
        {98.0f, 198.0f, 0.0f},
        {186.0f, 198.0f, 0.0f},
        {424.0f, 198.0f, 0.0f},
        {516.0f, 198.0f, 0.0f},
        {582.0f, 198.0f, 0.0f},
    }};
    bushes_ = {{
        {72.0f, 192.0f, 0.0f},  {144.0f, 188.0f, 0.0f}, {252.0f, 190.0f, 0.0f},
        {384.0f, 190.0f, 0.0f}, {474.0f, 188.0f, 0.0f}, {548.0f, 192.0f, 0.0f},
        {122.0f, 294.0f, 0.0f}, {468.0f, 294.0f, 0.0f},
    }};
    trunk_tools_pos_ = {258.0f, 246.0f, 0.0f};
    rebuild_obstacles();

    show_speech("Henry", "Flat shoulder. Cold gravel. Both right-side rims riding low.", 4.5f);
    update_context_prompt();
}

void PrologueScene::rebuild_obstacles() noexcept {
    obstacle_count_ = 0U;
    auto push_obs = [&](math::Vec2 center, math::Vec2 half) noexcept {
        if (obstacle_count_ < kMaxObstacles) {
            obstacles_[obstacle_count_++] = physics::SolidObstacle{center, half, 0U, 0U};
        }
    };

    // Sabotaged sedan chassis & wheel base (tight around 84x52 oblique body)
    push_obs({sedan_pos_.x, sedan_pos_.y - 6.0f}, {38.0f, 12.0f});

    for (const auto& g : guardrails_) {
        push_obs({g.x, g.y - 4.0f}, {17.0f, 6.0f});
    }
    for (const auto& b : bushes_) {
        push_obs({b.x, b.y - 5.0f}, {14.0f, 7.0f});
    }
    if (trunk_items_found_ > 0) {
        push_obs({trunk_tools_pos_.x, trunk_tools_pos_.y - 4.0f}, {15.0f, 7.0f});
    }
}

void PrologueScene::show_speech(std::string_view speaker,
                                std::string_view line,
                                float duration_sec) noexcept {
    active_speaker_.assign(speaker);
    active_line_.assign(line);
    speech_timer_ = duration_sec;
}

void PrologueScene::update_context_prompt() noexcept {
    context_prompt_.clear();
    if (journal_open_ || ambush_active_ || completed_) {
        return;
    }

    if (!inspected_front_tire_ && dist_xy(henry_pos_, front_tire_pos_) < 30.0f) {
        context_prompt_.assign("[F] Inspect front tire");
        return;
    }
    if (!inspected_rear_tire_ && dist_xy(henry_pos_, rear_tire_pos_) < 30.0f) {
        context_prompt_.assign("[F] Inspect rear tire");
        return;
    }
    if (dist_xy(henry_pos_, trunk_pos_) < 34.0f) {
        if (!both_tires_inspected()) {
            context_prompt_.assign("Check both tires first");
        } else if (!trunk_open_) {
            context_prompt_.assign("[F] Pop the trunk");
        } else if (trunk_items_found_ < kTrunkItemsTotal) {
            context_prompt_.assign("[F] Rummage trunk");
        }
        return;
    }
    if (both_tires_inspected() && !monet_breath_done_) {
        context_prompt_.assign("Hold [R] Steady breath");
    }
}

GameplayAudioCues PrologueScene::fixed_update(const input::InputState& input, float dt_sec) {
    GameplayAudioCues cues{};
    if (dt_sec <= 0.0f) {
        return cues;
    }

    using input::Action;
    henry_prev_ = henry_pos_;
    elapsed_sec_ += dt_sec;

    if (speech_timer_ > 0.0f) {
        speech_timer_ = std::max(0.0f, speech_timer_ - dt_sec);
        if (speech_timer_ <= 0.0f) {
            active_speaker_.clear();
            active_line_.clear();
        }
    }

    if (crouch_timer_ > 0.0f) {
        crouch_timer_ = std::max(0.0f, crouch_timer_ - dt_sec);
    }

    if (input.just_pressed(Action::Journal) && !ambush_active_ && !completed_) {
        journal_open_ = !journal_open_;
    }
    if (journal_open_) {
        henry_moving_ = false;
        henry_breathing_ = false;
        update_context_prompt();
        return cues;
    }

    // Ambush sequence: rapid approaching footsteps in the mist -> impact -> blackout
    if (ambush_active_) {
        henry_moving_ = false;
        henry_breathing_ = false;
        henry_crouching_ = false;
        henry_facing_left_ = true;
        ambush_timer_ += dt_sec;

        if (!impact_triggered_) {
            dread_ = std::min(96.0f, dread_ + 36.0f * dt_sec);
            ambush_step_accum_ += dt_sec;
            const float cadence = std::max(0.18f, 0.36f - ambush_timer_ * 0.08f);
            if (ambush_step_accum_ >= cadence) {
                ambush_step_accum_ = 0.0f;
                cues.approaching_footsteps = true;
            }
            if (ambush_timer_ >= 2.0f) {
                impact_triggered_ = true;
                cues.impact_blackout = true;
                active_narrative().set_flag("prologue_ambushed", true);
                show_speech("Henry", "Wait--", 0.5f);
            }
        } else {
            blackout_fade_ = std::min(1.0f, blackout_fade_ + dt_sec * 1.85f);
            if (blackout_fade_ >= 1.0f) {
                completed_ = true;
            }
        }
        update_context_prompt();
        return cues;
    }

    // Deep Breath beat under the Monet moonlight sky
    const bool breath_held = input.down(Action::DeepBreath);
    henry_breathing_ = breath_held;
    if (breath_held) {
        dread_ = std::max(6.0f, dread_ - 16.0f * dt_sec);
        breath_hold_sec_ += dt_sec;
        if (!monet_breath_done_ && breath_hold_sec_ >= 0.9f) {
            monet_breath_done_ = true;
            active_narrative().set_flag("prologue_monet_breath", true);
            active_narrative().record_journal_entry(narrative::JournalEntry{
                "prologue_monet_night",
                narrative::StoryAct::Prologue,
                "The Monet Night",
                "Two brand-new tires cut clean on a quiet road. Silver-rimmed clouds parted "
                "around a diamond moon--a classic Monet hanging over damp gravel.",
                false,
            });
            show_speech("Henry", "Silver-lined clouds over the plain. Like a classic Monet.", 4.5f);
        }
    } else {
        breath_hold_sec_ = 0.0f;
    }

    // Grounded roadside movement
    const math::Vec2 move = breath_held ? math::Vec2{} : input.move_axis();
    henry_moving_ = move.length_sq() > 0.01f;
    henry_crouching_ = crouch_timer_ > 0.0f;

    if (henry_moving_) {
        if (move.x < -0.1f) henry_facing_left_ = true;
        if (move.x > 0.1f) henry_facing_left_ = false;

        constexpr float kWalkSpeedPx = 68.0f;
        const math::Aabb2 road_bounds{52.0f, 188.0f, kWorldWidth - 52.0f, 290.0f};
        const auto mres = physics::move_against_obstacles(
            henry_pos_.xy(), {5.0f, 4.0f}, move * (kWalkSpeedPx * dt_sec), road_bounds, active_obstacles());
        henry_pos_.x = mres.position.x;
        henry_pos_.y = mres.position.y;

        henry_anim_t_ += dt_sec * 6.0f;
        step_timer_ += dt_sec;
        if (step_timer_ >= 0.34f) {
            step_timer_ = 0.0f;
            cues.gravel_step = true;
        }
    } else {
        henry_anim_t_ = 0.0f;
        step_timer_ = 0.18f;
    }

    // Interactions: inspect slashed tires -> pop & rummage messy trunk
    if (input.just_pressed(Action::Interact)) {
        if (!inspected_front_tire_ && dist_xy(henry_pos_, front_tire_pos_) < 30.0f) {
            inspected_front_tire_ = true;
            crouch_timer_ = 0.45f;
            dread_ = std::min(40.0f, dread_ + 8.0f);
            active_narrative().set_flag("prologue_inspected_front_tire", true);
            if (both_tires_inspected()) {
                active_narrative().set_flag("prologue_inspected_both_tires", true);
                show_speech("Henry", "Two tires. Both brand new. Not a nail.", 4.2f);
            } else {
                show_speech("Henry", "Clean slash across the front sidewall. Bought these Monday.", 4.0f);
            }
        } else if (!inspected_rear_tire_ && dist_xy(henry_pos_, rear_tire_pos_) < 30.0f) {
            inspected_rear_tire_ = true;
            crouch_timer_ = 0.45f;
            dread_ = std::min(40.0f, dread_ + 8.0f);
            active_narrative().set_flag("prologue_inspected_rear_tire", true);
            if (both_tires_inspected()) {
                active_narrative().set_flag("prologue_inspected_both_tires", true);
                show_speech("Henry", "Two tires. Both brand new. Not a nail.", 4.2f);
            } else {
                show_speech("Henry", "Rear tire's split straight through the rubber.", 4.0f);
            }
        } else if (dist_xy(henry_pos_, trunk_pos_) < 34.0f) {
            if (!both_tires_inspected()) {
                show_speech("Henry", "Should check the other tire before unloading the trunk.", 3.0f);
            } else if (trunk_items_found_ < kTrunkItemsTotal) {
                trunk_open_ = true;
                crouch_timer_ = 0.55f;
                cues.trunk_rummage = true;
                ++trunk_items_found_;
                rebuild_obstacles();
                if (trunk_items_found_ == 1) {
                    show_speech("Henry", "Spare tire buried under folders and dry cleaning.", 3.5f);
                } else if (trunk_items_found_ == 2) {
                    show_speech("Henry", "Lug wrench. Cold iron under the spare.", 3.5f);
                } else {
                    active_narrative().set_flag("prologue_rummaged_trunk", true);
                    ambush_active_ = true;
                    ambush_timer_ = 0.0f;
                    ambush_step_accum_ = 0.25f;
                    show_speech("Henry", "Scissor jack. Wait--footsteps on the gravel?", 2.4f);
                }
            }
        }
    }

    update_context_prompt();
    return cues;
}

} // namespace dorian::gameplay
