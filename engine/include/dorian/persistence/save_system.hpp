#pragma once

#include "dorian/input/input_state.hpp"
#include "dorian/math/vec.hpp"
#include "dorian/narrative/narrative_state.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace dorian::persistence {

inline constexpr int kCurrentSaveSchemaVersion = 1;
inline constexpr std::size_t kMaxSaveFlags = 512;
inline constexpr std::size_t kMaxSaveJournalEntries = 256;
inline constexpr std::size_t kMaxReplayFrames = 60U * 60U * 120U; // 2 hours at 60Hz

struct SaveSnapshot {
    int schema_version{kCurrentSaveSchemaVersion};
    narrative::StoryAct act{narrative::StoryAct::Prologue};
    math::Vec3 player_pos{};
    float warmth{100.0f};
    float stamina{100.0f};
    float hunger{100.0f};
    float dread{0.0f};
    std::uint64_t rng_state{0};
    std::uint64_t rng_inc{1};
    std::unordered_map<std::string, bool> flags;
    std::vector<narrative::JournalEntry> journal;
};

/// Validates save slot identifiers against path traversal and illegal characters.
[[nodiscard]] bool is_safe_slot_name(std::string_view slot_name) noexcept;

[[nodiscard]] std::string serialize_save(const SaveSnapshot& snapshot);

/// Parses and strictly bounds-validates an untrusted save JSON string.
[[nodiscard]] std::optional<SaveSnapshot> deserialize_save(std::string_view json_text,
                                                           std::string& out_error);

/// Deterministic tick-by-tick action log for headless regression and replay verification.
struct InputReplayLog {
    std::uint64_t seed{0};
    std::vector<input::ActionMask> frames;

    [[nodiscard]] std::string to_json() const;
    [[nodiscard]] static std::optional<InputReplayLog> from_json(std::string_view json_text,
                                                                 std::string& out_error);
};

} // namespace dorian::persistence
