#pragma once

#include <cstdint>

namespace dorian::core {

/// Deterministic PCG32 pseudo-random generator with serializable state for replays/saves.
class SeededRng {
public:
    explicit SeededRng(std::uint64_t seed = 0xD0A1A41898ULL) noexcept;

    [[nodiscard]] static SeededRng from_state(std::uint64_t state, std::uint64_t inc) noexcept;

    [[nodiscard]] std::uint32_t next_u32() noexcept;
    [[nodiscard]] float next_float() noexcept;
    [[nodiscard]] int range_int(int min_inclusive, int max_inclusive) noexcept;
    [[nodiscard]] float range_float(float min_val, float max_val) noexcept;

    [[nodiscard]] std::uint64_t state() const noexcept { return state_; }
    [[nodiscard]] std::uint64_t inc() const noexcept { return inc_; }

private:
    std::uint64_t state_{0};
    std::uint64_t inc_{0};
};

} // namespace dorian::core
