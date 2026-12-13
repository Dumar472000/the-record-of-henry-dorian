#include "dorian/gameplay/scene_manager.hpp"

#include <algorithm>

namespace dorian::gameplay {

std::string_view scene_id_name(SceneId id) noexcept {
    switch (id) {
        case SceneId::PrologueMonetNight:
            return "prologue_monet";
        case SceneId::Act1HollowRavens:
            return "act1_hollow";
        case SceneId::Act2Day5Hint:
            return "day5_hollow";
    }
    return "unknown";
}

SceneManager::SceneManager() {
    reset_full_campaign();
}

void SceneManager::reset_full_campaign() {
    shared_narrative_ = narrative::NarrativeState{};
    prologue_.attach_narrative(&shared_narrative_);
    act1_.attach_narrative(&shared_narrative_);
    day5_.attach_narrative(&shared_narrative_);

    transition_phase_ = TransitionPhase::None;
    transition_fade_ = 0.0f;
    scene_changed_this_tick_ = false;
    enter_scene(SceneId::PrologueMonetNight, true);
}

void SceneManager::jump_to_scene(SceneId id, bool reset_scene) {
    prologue_.attach_narrative(&shared_narrative_);
    act1_.attach_narrative(&shared_narrative_);
    day5_.attach_narrative(&shared_narrative_);

    transition_phase_ = TransitionPhase::None;
    transition_fade_ = 0.0f;
    enter_scene(id, reset_scene);
    scene_changed_this_tick_ = true;
}

void SceneManager::enter_scene(SceneId id, bool reset_scene) {
    active_scene_ = id;
    pending_scene_ = id;
    switch (id) {
        case SceneId::PrologueMonetNight:
            shared_narrative_.set_act(narrative::StoryAct::Prologue);
            if (reset_scene) {
                prologue_.reset();
            }
            break;
        case SceneId::Act1HollowRavens:
            shared_narrative_.set_act(narrative::StoryAct::ActI_WhiteExpanse);
            if (reset_scene) {
                act1_.reset();
            }
            break;
        case SceneId::Act2Day5Hint:
            shared_narrative_.set_act(narrative::StoryAct::ActII_TheHint);
            if (reset_scene) {
                day5_.reset();
            }
            break;
    }
}

bool SceneManager::journal_open() const noexcept {
    switch (active_scene_) {
        case SceneId::PrologueMonetNight:
            return prologue_.journal_open();
        case SceneId::Act1HollowRavens:
            return act1_.journal_open();
        case SceneId::Act2Day5Hint:
            return day5_.journal_open();
    }
    return false;
}

void SceneManager::set_journal_open(bool open) noexcept {
    switch (active_scene_) {
        case SceneId::PrologueMonetNight:
            prologue_.set_journal_open(open);
            break;
        case SceneId::Act1HollowRavens:
            act1_.set_journal_open(open);
            break;
        case SceneId::Act2Day5Hint:
            day5_.set_journal_open(open);
            break;
    }
}

bool SceneManager::firecraft_active() const noexcept {
    switch (active_scene_) {
        case SceneId::PrologueMonetNight:
            return false;
        case SceneId::Act1HollowRavens:
            return act1_.firecraft().active;
        case SceneId::Act2Day5Hint:
            return day5_.firecraft().active;
    }
    return false;
}

void SceneManager::cancel_firecraft() noexcept {
    switch (active_scene_) {
        case SceneId::PrologueMonetNight:
            break;
        case SceneId::Act1HollowRavens:
            act1_.cancel_firecraft();
            break;
        case SceneId::Act2Day5Hint:
            day5_.cancel_firecraft();
            break;
    }
}

GameplayAudioCues SceneManager::fixed_update(const input::InputState& input, float dt_sec) {
    GameplayAudioCues cues{};
    scene_changed_this_tick_ = false;
    if (dt_sec <= 0.0f) {
        return cues;
    }

    if (transition_phase_ == TransitionPhase::FadingOut) {
        transition_fade_ = std::min(1.0f, transition_fade_ + dt_sec * 1.8f);
        if (transition_fade_ >= 1.0f) {
            enter_scene(pending_scene_, true);
            scene_changed_this_tick_ = true;
            transition_phase_ = TransitionPhase::FadingIn;
            cues.scene_transition = true;
        }
        return cues;
    }

    if (transition_phase_ == TransitionPhase::FadingIn) {
        transition_fade_ = std::max(0.0f, transition_fade_ - dt_sec * 1.4f);
        if (transition_fade_ <= 0.0f) {
            transition_phase_ = TransitionPhase::None;
        }
    }

    switch (active_scene_) {
        case SceneId::PrologueMonetNight:
            cues = prologue_.fixed_update(input, dt_sec);
            if (prologue_.completed() && transition_phase_ == TransitionPhase::None) {
                pending_scene_ = SceneId::Act1HollowRavens;
                transition_phase_ = TransitionPhase::FadingOut;
                transition_fade_ = std::max(transition_fade_, prologue_.blackout_fade());
            }
            break;

        case SceneId::Act1HollowRavens:
            cues = act1_.fixed_update(input, dt_sec);
            if (act1_.completed() && transition_phase_ == TransitionPhase::None) {
                pending_scene_ = SceneId::Act2Day5Hint;
                transition_phase_ = TransitionPhase::FadingOut;
                transition_fade_ = std::max(transition_fade_, act1_.collapse_fade());
            }
            break;

        case SceneId::Act2Day5Hint:
            cues = day5_.fixed_update(input, dt_sec);
            break;
    }

    return cues;
}

} // namespace dorian::gameplay
