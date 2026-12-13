#pragma once

#include <cstdint>
#include <limits>

namespace dorian::ecs {

struct EntityId {
    static constexpr std::uint32_t kInvalidIndex = std::numeric_limits<std::uint32_t>::max();

    std::uint32_t index{kInvalidIndex};
    std::uint32_t generation{0};

    [[nodiscard]] constexpr bool valid() const noexcept { return index != kInvalidIndex; }
    constexpr bool operator==(const EntityId& other) const noexcept = default;
};

inline constexpr EntityId kInvalidEntity{};

} // namespace dorian::ecs
