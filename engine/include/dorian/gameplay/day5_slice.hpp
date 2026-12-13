#pragma once

#include "dorian/gameplay/audio_cues.hpp"
#include "dorian/gameplay/companion.hpp"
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

enum class PickupKind : std::uint8_t {
    BirchBark = 0,
    DeadfallTwigs = 1,
};

struct ForagePickup {
    PickupKind kind{PickupKind::BirchBark};
    math::Vec3 pos{};
    bool collected{false};
};

struct PineProp {
    math::Vec3 pos{};
    bool tall{true};
};

/// Complete headless simulation of Phase 3 ("Day 5: The Hint") across a 960x640 Pine Basin.
class Day5Slice {
public:
    static constexpr int kGridCols = 60;
    static constexpr int kGridRows = 40;
    static constexpr float kTileSize = 16.0f;
    static constexpr float kTierHeightPx = 12.0f;
    static constexpr std::size_t kPickupCount = 6U;
    static constexpr std::size_t kPineCount = 18U;
    static constexpr std::size_t kBoulderCount = 6U;
    static constexpr std::size_t kSedgeCount = 6U;
    static constexpr std::size_t kMaxObstacles = 36U;

    Day5Slice();

    void attach_narrative(narrative::NarrativeState* shared) noexcept {
        external_narrative_ = shared;
    }

    void reset();
    Day5AudioCues fixed_update(const input::InputState& input, float dt_sec);

    [[nodiscard]] const physics::ElevationGrid& grid() const noexcept { return grid_; }
    [[nodiscard]] bool is_playable_tile(int tx, int ty) const noexcept;
    [[nodiscard]] bool is_stairs_tile(int tx, int ty) const noexcept;
    [[nodiscard]] bool is_bridge_tile(int tx, int ty) const noexcept;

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
    [[nodiscard]] const CompanionState& companion() const noexcept { return companion_; }
    [[nodiscard]] const narrative::NarrativeState& narrative() const noexcept {
        return external_narrative_ != nullptr ? *external_narrative_ : narrative_;
    }
    [[nodiscard]] const std::array<ForagePickup, kPickupCount>& pickups() const noexcept {
        return pickups_;
    }

    [[nodiscard]] math::Vec3 fire_pos() const noexcept { return fire_pos_; }
    [[nodiscard]] math::Vec3 shelter_pos() const noexcept { return shelter_pos_; }
    [[nodiscard]] math::Vec3 shelter_spawn_pos() const noexcept { return shelter_spawn_pos_; }
    [[nodiscard]] math::Vec3 raven_pos() const noexcept { return raven_pos_; }
    [[nodiscard]] const std::array<PineProp, kPineCount>& pines() const noexcept { return pines_; }
    [[nodiscard]] const std::array<math::Vec3, kBoulderCount>& boulders() const noexcept {
        return boulders_;
    }
    [[nodiscard]] const std::array<math::Vec3, kSedgeCount>& sedge_tufts() const noexcept {
        return sedge_tufts_;
    }
    [[nodiscard]] std::span<const physics::SolidObstacle> active_obstacles() const noexcept {
        return std::span<const physics::SolidObstacle>(obstacles_.data(), obstacle_count_);
    }

    [[nodiscard]] bool journal_open() const noexcept { return journal_open_; }
    void set_journal_open(bool open) noexcept { journal_open_ = open; }
    void cancel_firecraft() noexcept {
        firecraft_.active = false;
        firecraft_.steady_sparks = 0;
    }

    [[nodiscard]] std::string_view active_speaker() const noexcept { return active_speaker_; }
    [[nodiscard]] std::string_view active_dialogue_line() const noexcept { return active_line_; }
    [[nodiscard]] std::string_view context_prompt() const noexcept { return context_prompt_; }
    [[nodiscard]] float wind_exposure() const noexcept { return wind_exposure_; }
    [[nodiscard]] float elapsed_sec() const noexcept { return elapsed_sec_; }
    [[nodiscard]] float collapse_fade() const noexcept { return collapse_fade_; }

private:
    narrative::NarrativeState& active_narrative() noexcept {
        return external_narrative_ != nullptr ? *external_narrative_ : narrative_;
    }

    void build_basin_terrain() noexcept;
    void rebuild_obstacles() noexcept;
    void show_speech(std::string_view speaker, std::string_view line, float duration_sec) noexcept;
    void update_context_prompt() noexcept;

    physics::ElevationGrid grid_{kGridCols, kGridRows, kTileSize, kTierHeightPx};

    SurvivalTuning tuning_{};
    SurvivalState survival_{};
    ForageInventory inventory_{};
    FirecraftState firecraft_{};
    CompanionState companion_{};
    narrative::NarrativeState narrative_{};
    narrative::NarrativeState* external_narrative_{nullptr};
    std::array<ForagePickup, kPickupCount> pickups_{};

    math::Vec3 henry_prev_{};
    math::Vec3 henry_pos_{};
    bool henry_facing_left_{false};
    bool henry_moving_{false};
    bool henry_climbing_{false};
    bool henry_shivering_{false};
    float henry_anim_t_{0.0f};
    float step_timer_{0.0f};

    math::Vec3 fire_pos_{472.0f, 286.0f, 24.0f};
    math::Vec3 shelter_pos_{152.0f, 468.0f, 0.0f};
    math::Vec3 shelter_spawn_pos_{172.0f, 490.0f, 0.0f};
    math::Vec3 raven_pos_{216.0f, 386.0f, 12.0f};
    bool raven_cawed_{false};

    std::array<PineProp, kPineCount> pines_{};
    std::array<math::Vec3, kBoulderCount> boulders_{};
    std::array<math::Vec3, kSedgeCount> sedge_tufts_{};
    std::array<physics::SolidObstacle, kMaxObstacles> obstacles_{};
    std::size_t obstacle_count_{0U};

    bool journal_open_{false};
    std::string active_speaker_;
    std::string active_line_;
    float speech_timer_{0.0f};
    std::string context_prompt_;
    float wind_exposure_{0.4f};
    float elapsed_sec_{0.0f};
    float collapse_fade_{0.0f};
};

} // namespace dorian::gameplay
