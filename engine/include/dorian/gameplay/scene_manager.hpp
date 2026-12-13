#pragma once

#include "dorian/gameplay/act1_hollow_scene.hpp"
#include "dorian/gameplay/audio_cues.hpp"
#include "dorian/gameplay/day5_slice.hpp"
#include "dorian/gameplay/prologue_scene.hpp"
#include "dorian/input/input_state.hpp"
#include "dorian/narrative/narrative_state.hpp"

#include <cstdint>
#include <string_view>

namespace dorian::gameplay {

enum class SceneId : std::uint8_t {
    PrologueMonetNight = 0,
    Act1HollowRavens = 1,
    Act2Day5Hint = 2,
};

[[nodiscard]] std::string_view scene_id_name(SceneId id) noexcept;

/// Headless campaign director owning the shared NarrativeState and Prologue -> Act I -> Act II flow.
class SceneManager {
public:
    SceneManager();

    void reset_full_campaign();
    void jump_to_scene(SceneId id, bool reset_scene = true);

    GameplayAudioCues fixed_update(const input::InputState& input, float dt_sec);

    [[nodiscard]] SceneId active_scene() const noexcept { return active_scene_; }
    [[nodiscard]] bool scene_changed_this_tick() const noexcept { return scene_changed_this_tick_; }
    [[nodiscard]] float transition_fade() const noexcept { return transition_fade_; }

    [[nodiscard]] narrative::NarrativeState& narrative() noexcept { return shared_narrative_; }
    [[nodiscard]] const narrative::NarrativeState& narrative() const noexcept {
        return shared_narrative_;
    }

    [[nodiscard]] PrologueScene& prologue() noexcept { return prologue_; }
    [[nodiscard]] const PrologueScene& prologue() const noexcept { return prologue_; }

    [[nodiscard]] Act1HollowScene& act1() noexcept { return act1_; }
    [[nodiscard]] const Act1HollowScene& act1() const noexcept { return act1_; }

    [[nodiscard]] Day5Slice& day5() noexcept { return day5_; }
    [[nodiscard]] const Day5Slice& day5() const noexcept { return day5_; }

    [[nodiscard]] bool journal_open() const noexcept;
    void set_journal_open(bool open) noexcept;
    [[nodiscard]] bool firecraft_active() const noexcept;
    void cancel_firecraft() noexcept;

private:
    enum class TransitionPhase : std::uint8_t {
        None = 0,
        FadingOut = 1,
        FadingIn = 2,
    };

    void enter_scene(SceneId id, bool reset_scene);

    narrative::NarrativeState shared_narrative_{};
    PrologueScene prologue_{};
    Act1HollowScene act1_{};
    Day5Slice day5_{};

    SceneId active_scene_{SceneId::PrologueMonetNight};
    SceneId pending_scene_{SceneId::PrologueMonetNight};
    TransitionPhase transition_phase_{TransitionPhase::None};
    float transition_fade_{0.0f};
    bool scene_changed_this_tick_{false};
};

} // namespace dorian::gameplay
