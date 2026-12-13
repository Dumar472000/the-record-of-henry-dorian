#pragma once

#include "dorian/math/vec.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

namespace dorian::gameplay {

enum class DhurwinPhase : std::uint8_t {
    Hidden = 0,
    WaitingAtOverlook = 1,
    GuidingToShelter = 2,
    AtCampfire = 3,
};

enum class CallDhurwinResponse : std::uint8_t {
    None = 0,
    EchoOnly = 1,
    PointsToTinder = 2,
    PointsToFirePit = 3,
    SteadyYourHands = 4,
    QuietCampfire = 5,
};

struct HintMarker {
    std::uint8_t id{0U};
    math::Vec3 pos{};
    bool discovered{false};
    bool is_cairn{false};
};

struct PastelDustMote {
    math::Vec3 pos{};
    float age_sec{99.0f}; // >= kDustLifetimeSec means inactive
};

struct CompanionState {
    static constexpr std::size_t kHintCount = 3U;
    static constexpr std::size_t kDustPoolSize = 24U;
    static constexpr float kDustLifetimeSec = 3.0f; // Foreshadowing Matrix: vanishes in 3s!

    DhurwinPhase phase{DhurwinPhase::Hidden};
    math::Vec3 pos{};
    math::Vec3 prev_pos{};
    bool facing_left{true};
    bool moving{false};
    bool pointing{false};
    float call_ripple{0.0f};
    int hints_discovered{0};
    std::array<HintMarker, kHintCount> hints{};
    std::array<PastelDustMote, kDustPoolSize> dust_trail{};
    float dust_spawn_timer{0.0f};
    std::size_t next_dust_idx{0U};
};

struct CompanionStepResult {
    int discovered_hint_id{-1}; // -1 if none discovered this tick
    bool met_dhurwin{false};
    bool dhurwin_nearby{false};
    CallDhurwinResponse call_response{CallDhurwinResponse::None};
};

/// Steps "The Hint" clue discovery, Dhurwin's physical-free companion AI, and fading pastel dust.
[[nodiscard]] CompanionStepResult step_companion(CompanionState& state,
                                                 math::Vec3 henry_pos,
                                                 math::Vec3 fire_pos,
                                                 bool has_tinder,
                                                 bool fire_lit,
                                                 bool call_just_pressed,
                                                 float dt_sec) noexcept;

} // namespace dorian::gameplay
