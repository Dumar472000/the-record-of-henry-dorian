#pragma once

#include "dorian/math/vec.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

namespace dorian::input {

enum class Action : std::uint8_t {
    MoveUp = 0,
    MoveDown = 1,
    MoveLeft = 2,
    MoveRight = 3,
    Climb = 4,
    Interact = 5,
    CallDhurwin = 6,
    DeepBreath = 7,
    Journal = 8,
    Pause = 9,
    Count = 10,
};

using ActionMask = std::uint32_t;

constexpr ActionMask action_bit(Action action) noexcept {
    return 1U << static_cast<std::uint32_t>(action);
}

/// Platform-agnostic action input state with edge detection and input buffering.
class InputState {
public:
    static constexpr float kDefaultBufferSec = 0.12f;

    explicit InputState(float buffer_window_sec = kDefaultBufferSec) noexcept;

    void advance_frame(ActionMask next_mask, float dt_sec) noexcept;

    [[nodiscard]] bool down(Action action) const noexcept;
    [[nodiscard]] bool just_pressed(Action action) const noexcept;
    [[nodiscard]] bool just_released(Action action) const noexcept;

    /// Returns true once if `action` was pressed within the buffer window, then consumes it.
    [[nodiscard]] bool consume_buffered(Action action) noexcept;

    /// Normalized movement vector derived from directional actions.
    [[nodiscard]] math::Vec2 move_axis() const noexcept;

    [[nodiscard]] ActionMask raw_mask() const noexcept { return current_mask_; }

private:
    static constexpr std::size_t kActionCount = static_cast<std::size_t>(Action::Count);

    float buffer_window_sec_{kDefaultBufferSec};
    ActionMask prev_mask_{0};
    ActionMask current_mask_{0};
    std::array<float, kActionCount> buffer_timers_{};
};

} // namespace dorian::input
