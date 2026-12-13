#include "dorian/input/input_state.hpp"

#include <algorithm>
#include <cmath>

namespace dorian::input {

InputState::InputState(float buffer_window_sec) noexcept
    : buffer_window_sec_((std::isfinite(buffer_window_sec) && buffer_window_sec > 0.0f)
                             ? buffer_window_sec
                             : kDefaultBufferSec) {}

void InputState::advance_frame(ActionMask next_mask, float dt_sec) noexcept {
    prev_mask_ = current_mask_;
    current_mask_ = next_mask;
    const float clamped_dt = (std::isfinite(dt_sec) && dt_sec > 0.0f) ? dt_sec : 0.0f;

    for (std::size_t i = 0; i < kActionCount; ++i) {
        const auto action = static_cast<Action>(i);
        if (just_pressed(action)) {
            buffer_timers_[i] = buffer_window_sec_;
        } else if (buffer_timers_[i] > 0.0f) {
            buffer_timers_[i] = std::max(0.0f, buffer_timers_[i] - clamped_dt);
        }
    }
}

bool InputState::down(Action action) const noexcept {
    return (current_mask_ & action_bit(action)) != 0U;
}

bool InputState::just_pressed(Action action) const noexcept {
    const ActionMask bit = action_bit(action);
    return (current_mask_ & bit) != 0U && (prev_mask_ & bit) == 0U;
}

bool InputState::just_released(Action action) const noexcept {
    const ActionMask bit = action_bit(action);
    return (current_mask_ & bit) == 0U && (prev_mask_ & bit) != 0U;
}

bool InputState::consume_buffered(Action action) noexcept {
    const auto idx = static_cast<std::size_t>(action);
    if (idx >= kActionCount || buffer_timers_[idx] <= 0.0f) {
        return false;
    }
    buffer_timers_[idx] = 0.0f;
    return true;
}

math::Vec2 InputState::move_axis() const noexcept {
    math::Vec2 axis{};
    if (down(Action::MoveRight)) {
        axis.x += 1.0f;
    }
    if (down(Action::MoveLeft)) {
        axis.x -= 1.0f;
    }
    if (down(Action::MoveDown)) {
        axis.y += 1.0f;
    }
    if (down(Action::MoveUp)) {
        axis.y -= 1.0f;
    }
    return axis.normalized();
}

} // namespace dorian::input
