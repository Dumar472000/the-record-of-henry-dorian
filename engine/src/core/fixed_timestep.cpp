#include "dorian/core/fixed_timestep.hpp"

#include <algorithm>

namespace dorian::core {

FixedTimestep::FixedTimestep(double fixed_dt, double max_frame_dt) noexcept
    : fixed_dt_(fixed_dt > 0.0 ? fixed_dt : kDefaultFixedDt),
      max_frame_dt_(max_frame_dt > 0.0 ? max_frame_dt : kMaxFrameDt) {}

std::uint32_t FixedTimestep::advance(double raw_frame_dt) noexcept {
    if (raw_frame_dt <= 0.0) {
        return 0;
    }

    const double clamped_dt = std::min(raw_frame_dt, max_frame_dt_);
    accumulator_ += clamped_dt;

    std::uint32_t ticks = 0;
    while (accumulator_ >= fixed_dt_) {
        accumulator_ -= fixed_dt_;
        ++ticks;
        ++total_ticks_;
    }

    return ticks;
}

double FixedTimestep::interpolation_alpha() const noexcept {
    return std::clamp(accumulator_ / fixed_dt_, 0.0, 1.0);
}

} // namespace dorian::core
