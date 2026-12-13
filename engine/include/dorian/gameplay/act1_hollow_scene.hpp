#pragma once

#include "dorian/gameplay/audio_cues.hpp"
#include "dorian/gameplay/firecraft.hpp"
#include "dorian/gameplay/survival.hpp"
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

struct RavenActor {
    math::Vec3 pos{};
    math::Vec3 prev_pos{};
    bool flying{false};
    float wing_t{0.0f};
    float vx{0.0f};
    float vy{0.0f};
};

struct ColdTwigPickup {
    math::Vec3 pos{};
    bool collected{false};
};

/// Headless simulation of Act I ("Hollow of the Ravens" — Days 1-4) across a 960x640 snow bowl.
class Act1HollowScene {
public:
    static constexpr int kGridCols = 60;
    static constexpr int kGridRows = 40;
    static constexpr float kTileSize = 16.0f;
    static constexpr float kTierHeightPx = 12.0f;
    static constexpr std::size_t kRavenCount = 3U;
    static constexpr std::size_t kTwigCount = 2U;
    static constexpr std::size_t kBloodTrailCount = 5U;
    static constexpr std::size_t kCragCount = 12U;
    static constexpr std::size_t kMaxObstacles = 24U;

    Act1HollowScene();

    void attach_narrative(narrative::NarrativeState* shared) noexcept {
        external_narrative_ = shared;
    }

    void reset();
    GameplayAudioCues fixed_update(const input::InputState& input, float dt_sec);

    [[nodiscard]] const physics::ElevationGrid& grid() const noexcept { return grid_; }
    [[nodiscard]] bool is_playable_tile(int tx, int ty) const noexcept;
    [[nodiscard]] bool is_stairs_tile(int tx, int ty) const noexcept;

    [[nodiscard]] math::Vec3 henry_pos() const noexcept { return henry_pos_; }
    [[nodiscard]] math::Vec3 henry_prev_pos() const noexcept { return henry_prev_; }
    [[nodiscard]] bool henry_facing_left() const noexcept { return henry_facing_left_; }
    [[nodiscard]] bool henry_moving() const noexcept { return henry_moving_; }
    [[nodiscard]] bool henry_climbing() const noexcept { return henry_climbing_; }
    [[nodiscard]] bool henry_shivering() const noexcept { return henry_shivering_; }
    [[nodiscard]] float henry_anim_t() const noexcept { return henry_anim_t_; }

    [[nodiscard]] SurvivalState& survival() noexcept { return survival_; }
    [[nodiscard]] const SurvivalState& survival() const noexcept { return survival_; }
    [[nodiscard]] SurvivalTuning& tuning() noexcept { return tuning_; }
    [[nodiscard]] const SurvivalTuning& tuning() const noexcept { return tuning_; }
    [[nodiscard]] const ForageInventory& inventory() const noexcept { return inventory_; }
    [[nodiscard]] const FirecraftState& firecraft() const noexcept { return firecraft_; }

    [[nodiscard]] bool bare_state() const noexcept { return !has_wraps_; }
    [[nodiscard]] bool has_wraps() const noexcept { return has_wraps_; }
    [[nodiscard]] bool ravens_scattered() const noexcept { return ravens_scattered_; }
    [[nodiscard]] bool saw_blood_trail() const noexcept { return saw_blood_trail_; }
    [[nodiscard]] bool rabbit_harvested() const noexcept { return rabbit_harvested_; }
    [[nodiscard]] bool failed_fire_attempted() const noexcept { return failed_fire_attempted_; }
    [[nodiscard]] bool ready_for_shelter_end() const noexcept {
        return has_wraps_ && rabbit_harvested_ && failed_fire_attempted_;
    }

    [[nodiscard]] bool shelter_montage_active() const noexcept { return shelter_montage_active_; }
    [[nodiscard]] int day_card_index() const noexcept { return day_card_index_; }
    [[nodiscard]] std::string_view day_card_text() const noexcept;
    [[nodiscard]] bool completed() const noexcept { return completed_; }

    [[nodiscard]] const std::array<RavenActor, kRavenCount>& ravens() const noexcept { return ravens_; }
    [[nodiscard]] const std::array<ColdTwigPickup, kTwigCount>& twigs() const noexcept { return twigs_; }
    [[nodiscard]] const std::array<math::Vec3, kBloodTrailCount>& blood_trail() const noexcept {
        return blood_trail_;
    }
    [[nodiscard]] const std::array<math::Vec3, kCragCount>& crags() const noexcept {
        return crags_;
    }
    [[nodiscard]] std::span<const physics::SolidObstacle> active_obstacles() const noexcept {
        return std::span<const physics::SolidObstacle>(obstacles_.data(), obstacle_count_);
    }

    [[nodiscard]] math::Vec3 shelter_pos() const noexcept { return shelter_pos_; }
    [[nodiscard]] math::Vec3 shelter_spawn_pos() const noexcept { return shelter_spawn_pos_; }
    [[nodiscard]] math::Vec3 wraps_pos() const noexcept { return wraps_pos_; }
    [[nodiscard]] math::Vec3 rabbit_pos() const noexcept { return rabbit_pos_; }
    [[nodiscard]] math::Vec3 firepit_pos() const noexcept { return firepit_pos_; }

    [[nodiscard]] bool journal_open() const noexcept { return journal_open_; }
    void set_journal_open(bool open) noexcept { journal_open_ = open; }
    void cancel_firecraft() noexcept {
        firecraft_.active = false;
        firecraft_.steady_sparks = 0;
    }

    [[nodiscard]] const narrative::NarrativeState& narrative() const noexcept {
        return external_narrative_ != nullptr ? *external_narrative_ : owned_narrative_;
    }

    [[nodiscard]] std::string_view active_speaker() const noexcept { return active_speaker_; }
    [[nodiscard]] std::string_view active_dialogue_line() const noexcept { return active_line_; }
    [[nodiscard]] std::string_view context_prompt() const noexcept { return context_prompt_; }
    [[nodiscard]] float wind_exposure() const noexcept { return wind_exposure_; }
    [[nodiscard]] float elapsed_sec() const noexcept { return elapsed_sec_; }
    [[nodiscard]] float collapse_fade() const noexcept { return collapse_fade_; }

private:
    narrative::NarrativeState& active_narrative() noexcept {
        return external_narrative_ != nullptr ? *external_narrative_ : owned_narrative_;
    }

    void build_hollow_terrain() noexcept;
    void rebuild_obstacles() noexcept;
    void show_speech(std::string_view speaker, std::string_view line, float duration_sec) noexcept;
    void update_context_prompt() noexcept;

    physics::ElevationGrid grid_{kGridCols, kGridRows, kTileSize, kTierHeightPx};
    SurvivalTuning tuning_{};
    SurvivalState survival_{};
    ForageInventory inventory_{};
    FirecraftState firecraft_{};
    narrative::NarrativeState owned_narrative_{};
    narrative::NarrativeState* external_narrative_{nullptr};

    math::Vec3 henry_prev_{};
    math::Vec3 henry_pos_{};
    bool henry_facing_left_{false};
    bool henry_moving_{false};
    bool henry_climbing_{false};
    bool henry_shivering_{true};
    float henry_anim_t_{0.0f};
    float step_timer_{0.0f};

    std::array<RavenActor, kRavenCount> ravens_{};
    std::array<ColdTwigPickup, kTwigCount> twigs_{};
    std::array<math::Vec3, kBloodTrailCount> blood_trail_{};
    std::array<math::Vec3, kCragCount> crags_{};
    std::array<physics::SolidObstacle, kMaxObstacles> obstacles_{};
    std::size_t obstacle_count_{0U};

    math::Vec3 shelter_pos_{156.0f, 486.0f, 0.0f};
    math::Vec3 shelter_spawn_pos_{166.0f, 498.0f, 0.0f};
    math::Vec3 wraps_pos_{128.0f, 356.0f, 0.0f};
    math::Vec3 firepit_pos_{288.0f, 444.0f, 0.0f};
    math::Vec3 rabbit_pos_{608.0f, 204.0f, 24.0f};

    bool wake_caw_fired_{false};
    bool ravens_scattered_{false};
    bool has_wraps_{false};
    bool saw_blood_trail_{false};
    bool rabbit_harvested_{false};
    bool failed_fire_attempted_{false};

    bool shelter_montage_active_{false};
    int day_card_index_{0}; // 0=inactive, 1=Day 2, 2=Day 3, 3=Day 4
    float day_card_timer_{0.0f};
    bool completed_{false};

    bool journal_open_{false};
    std::string active_speaker_;
    std::string active_line_;
    float speech_timer_{0.0f};
    std::string context_prompt_;
    float wind_exposure_{0.65f};
    float elapsed_sec_{0.0f};
    float collapse_fade_{0.0f};
};

} // namespace dorian::gameplay
