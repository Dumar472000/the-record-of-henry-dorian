#pragma once

#include <cmath>

namespace dorian::math {

struct Vec2 {
    float x{0.0f};
    float y{0.0f};

    constexpr Vec2 operator+(Vec2 rhs) const noexcept { return {x + rhs.x, y + rhs.y}; }
    constexpr Vec2 operator-(Vec2 rhs) const noexcept { return {x - rhs.x, y - rhs.y}; }
    constexpr Vec2 operator*(float s) const noexcept { return {x * s, y * s}; }

    [[nodiscard]] float length_sq() const noexcept { return x * x + y * y; }
    [[nodiscard]] float length() const noexcept { return std::sqrt(length_sq()); }

    [[nodiscard]] Vec2 normalized() const noexcept {
        const float len = length();
        return len > 1e-6f ? Vec2{x / len, y / len} : Vec2{0.0f, 0.0f};
    }
};

struct Vec3 {
    float x{0.0f};
    float y{0.0f};
    float z{0.0f}; // Elevation in world pixels above valley floor

    constexpr Vec3 operator+(Vec3 rhs) const noexcept { return {x + rhs.x, y + rhs.y, z + rhs.z}; }
    constexpr Vec3 operator-(Vec3 rhs) const noexcept { return {x - rhs.x, y - rhs.y, z - rhs.z}; }
    constexpr Vec3 operator*(float s) const noexcept { return {x * s, y * s, z * s}; }

    [[nodiscard]] constexpr Vec2 xy() const noexcept { return {x, y}; }
};

constexpr Vec2 lerp(Vec2 a, Vec2 b, float t) noexcept {
    return {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t};
}

constexpr Vec3 lerp(Vec3 a, Vec3 b, float t) noexcept {
    return {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t};
}

/// Top-down oblique projection: higher elevation z lifts screenY upward.
constexpr Vec2 project_oblique(Vec3 pos) noexcept {
    return {pos.x, pos.y - pos.z};
}

struct Aabb2 {
    float min_x{0.0f};
    float min_y{0.0f};
    float max_x{0.0f};
    float max_y{0.0f};

    [[nodiscard]] static constexpr Aabb2 from_center(Vec2 center, Vec2 half_extents) noexcept {
        return {
            center.x - half_extents.x,
            center.y - half_extents.y,
            center.x + half_extents.x,
            center.y + half_extents.y,
        };
    }

    [[nodiscard]] constexpr bool overlaps(const Aabb2& other) const noexcept {
        return min_x < other.max_x && max_x > other.min_x &&
               min_y < other.max_y && max_y > other.min_y;
    }

    [[nodiscard]] constexpr bool contains(Vec2 p) const noexcept {
        return p.x >= min_x && p.x <= max_x && p.y >= min_y && p.y <= max_y;
    }
};

} // namespace dorian::math
