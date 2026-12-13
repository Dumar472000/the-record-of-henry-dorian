#include "dorian/core/event_bus.hpp"
#include "dorian/input/input_state.hpp"

#include <doctest/doctest.h>

namespace {
struct DhurwinCalledEvent {
    int act_index{0};
};
} // namespace

TEST_CASE("InputState tracks pressed, released, normalized diagonal axis, and single-consume buffer") {
    using dorian::input::Action;
    using dorian::input::action_bit;

    dorian::input::InputState input(0.12f);

    // Frame 1: Press CallDhurwin + diagonal Up/Right
    const auto mask1 = action_bit(Action::CallDhurwin) | action_bit(Action::MoveUp) |
                       action_bit(Action::MoveRight);
    input.advance_frame(mask1, 1.0f / 60.0f);

    CHECK(input.down(Action::CallDhurwin));
    CHECK(input.just_pressed(Action::CallDhurwin));
    CHECK_FALSE(input.just_released(Action::CallDhurwin));

    const auto axis = input.move_axis();
    CHECK(axis.length() == doctest::Approx(1.0f).epsilon(1e-4));
    CHECK(axis.x > 0.0f);
    CHECK(axis.y < 0.0f); // Up = -Y in 2D top-down coordinates

    // Frame 2 (0.05s later): Released, still within 0.12s buffer window
    input.advance_frame(0U, 0.05f);
    CHECK_FALSE(input.down(Action::CallDhurwin));
    CHECK(input.just_released(Action::CallDhurwin));
    CHECK(input.consume_buffered(Action::CallDhurwin));
    CHECK_FALSE(input.consume_buffered(Action::CallDhurwin)); // Consumed once only

    // Frame 3: Press Interact, let 0.20s expire -> buffer should lapse
    input.advance_frame(action_bit(Action::Interact), 0.016f);
    input.advance_frame(0U, 0.20f);
    CHECK_FALSE(input.consume_buffered(Action::Interact));
}

TEST_CASE("EventBus delivers typed events in FIFO order and clears on drain") {
    dorian::core::EventBus bus;
    bus.publish(DhurwinCalledEvent{2});
    bus.publish(DhurwinCalledEvent{4});
    CHECK(bus.pending_count<DhurwinCalledEvent>() == 2);

    std::vector<int> seen;
    bus.drain<DhurwinCalledEvent>([&](const DhurwinCalledEvent& ev) {
        seen.push_back(ev.act_index);
    });

    REQUIRE(seen.size() == 2);
    CHECK(seen[0] == 2);
    CHECK(seen[1] == 4);
    CHECK(bus.pending_count<DhurwinCalledEvent>() == 0);
}

TEST_CASE("EventBus safely preserves re-entrant events published during drain without iterator invalidation") {
    dorian::core::EventBus bus;
    bus.publish(DhurwinCalledEvent{1});

    std::vector<int> first_pass;
    bus.drain<DhurwinCalledEvent>([&](const DhurwinCalledEvent& ev) {
        first_pass.push_back(ev.act_index);
        if (ev.act_index == 1) {
            // Publish multiple follow-up events to force potential reallocation
            for (int k = 10; k < 20; ++k) {
                bus.publish(DhurwinCalledEvent{k});
            }
        }
    });

    REQUIRE(first_pass.size() == 1);
    CHECK(first_pass[0] == 1);
    CHECK(bus.pending_count<DhurwinCalledEvent>() == 10);

    std::vector<int> second_pass;
    bus.drain<DhurwinCalledEvent>([&](const DhurwinCalledEvent& ev) {
        second_pass.push_back(ev.act_index);
    });
    REQUIRE(second_pass.size() == 10);
    CHECK(second_pass.front() == 10);
    CHECK(second_pass.back() == 19);
}
