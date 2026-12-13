#include "dorian/core/rng.hpp"

#include <limits>

namespace dorian::core {

namespace {
constexpr std::uint64_t kPcgMultiplier = 6364136223846793005ULL;
constexpr std::uint64_t kDefaultStream = 0xDA3E39CB94B95BDBULL;
} // namespace

SeededRng::SeededRng(std::uint64_t seed) noexcept {
    state_ = 0;
    inc_ = (kDefaultStream << 1U) | 1ULL;
    (void)next_u32();
    state_ += seed;
    (void)next_u32();
}

SeededRng SeededRng::from_state(std::uint64_t state, std::uint64_t inc) noexcept {
    SeededRng rng{};
    rng.state_ = state;
    rng.inc_ = inc | 1ULL;
    return rng;
}

std::uint32_t SeededRng::next_u32() noexcept {
    const std::uint64_t oldstate = state_;
    state_ = oldstate * kPcgMultiplier + inc_;
    const auto xorshifted = static_cast<std::uint32_t>(((oldstate >> 18U) ^ oldstate) >> 27U);
    const auto rot = static_cast<std::uint32_t>(oldstate >> 59U);
    return (xorshifted >> rot) | (xorshifted << ((0U - rot) & 31U));
}

float SeededRng::next_float() noexcept {
    // Upper 24 bits -> exact IEEE-754 float in [0.0f, 1.0f)
    return static_cast<float>(next_u32() >> 8U) * (1.0f / 16777216.0f);
}

int SeededRng::range_int(int min_inclusive, int max_inclusive) noexcept {
    if (min_inclusive >= max_inclusive) {
        return min_inclusive;
    }
    const auto span =
        static_cast<std::uint64_t>(static_cast<std::int64_t>(max_inclusive) -
                                   static_cast<std::int64_t>(min_inclusive)) +
        1ULL;

    // Full 32-bit span has zero modulo bias directly
    if (span > static_cast<std::uint64_t>(std::numeric_limits<std::uint32_t>::max())) {
        return static_cast<int>(static_cast<std::int64_t>(min_inclusive) +
                                static_cast<std::int64_t>(next_u32()));
    }

    // Standard PCG32 unbiased rejection sampling
    const auto bound = static_cast<std::uint32_t>(span);
    const std::uint32_t threshold = (0U - bound) % bound;
    std::uint32_t r = 0;
    do {
        r = next_u32();
    } while (r < threshold);

    return static_cast<int>(static_cast<std::int64_t>(min_inclusive) +
                            static_cast<std::int64_t>(r % bound));
}

float SeededRng::range_float(float min_val, float max_val) noexcept {
    if (min_val >= max_val) {
        return min_val;
    }
    return min_val + next_float() * (max_val - min_val);
}

} // namespace dorian::core
