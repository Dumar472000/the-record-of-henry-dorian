#pragma once

#include <cstdint>

namespace dorian::core {

/// Deterministic fixed-timestep accumulator with spiral-of-death clamping
/// and normalized interpolation alpha for smooth variable-refresh rendering.
class FixedTimestep {
public:
    static constexpr double kDefaultFixedDt = 1.0 / 60.0;
    static constexpr double kMaxFrameDt = 0.25;

    explicit FixedTimestep(double fixed_dt = kDefaultFixedDt,
                           double max_frame_dt = kMaxFrameDt) noexcept;

    /// Accumulates elapsed frame time (clamped to max_frame_dt) and returns
    /// the exact number of fixed simulation ticks to execute this frame.
    [[nodiscard]] std::uint32_t advance(double raw_frame_dt) noexcept;

    /// Normalized interpolation factor in [0.0, 1.0) for blending previous and current state.
    [[nodiscard]] double interpolation_alpha() const noexcept;

    [[nodiscard]] double fixed_dt() const noexcept { return fixed_dt_; }
    [[nodiscard]] std::uint64_t total_ticks() const noexcept { return total_ticks_; }

private:
    double fixed_dt_;
    double max_frame_dt_;
    double accumulator_{0.0};
    std::uint64_t total_ticks_{0};
};

} // namespace dorian::core
