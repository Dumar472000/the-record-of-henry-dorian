#pragma once

#include "dorian/ecs/entity.hpp"
#include "dorian/math/vec.hpp"

#include <cstdint>
#include <span>
#include <vector>

namespace dorian::physics {

enum class TileFlag : std::uint8_t {
    None = 0,
    Blocked = 1U << 0U,
    DeepSnow = 1U << 1U,
    Sheltered = 1U << 2U,
    ExposedRidge = 1U << 3U,
    VantageLookout = 1U << 4U,
};

constexpr std::uint8_t operator|(TileFlag a, TileFlag b) noexcept {
    return static_cast<std::uint8_t>(a) | static_cast<std::uint8_t>(b);
}

constexpr bool has_flag(std::uint8_t mask, TileFlag flag) noexcept {
    return (mask & static_cast<std::uint8_t>(flag)) != 0U;
}

struct TileCell {
    std::uint8_t elevation{0}; // 0..6 alpine terrace tier
    std::uint8_t flags{0};
};

/// Contiguous 2D oblique terrain grid storing elevation tiers and survival terrain flags.
class ElevationGrid {
public:
    static constexpr std::uint8_t kMaxElevationTier = 6U;

    ElevationGrid(int width, int height, float tile_size = 16.0f, float tier_height_px = 12.0f);

    void set_tile(int tx, int ty, std::uint8_t elevation, std::uint8_t flags = 0) noexcept;
    [[nodiscard]] TileCell tile_at(int tx, int ty) const noexcept;
    [[nodiscard]] TileCell sample_world(math::Vec2 world_pos) const noexcept;

    [[nodiscard]] float z_for_tier(std::uint8_t tier) const noexcept {
        return static_cast<float>(tier) * tier_height_px_;
    }

    [[nodiscard]] int width() const noexcept { return width_; }
    [[nodiscard]] int height() const noexcept { return height_; }
    [[nodiscard]] float tile_size() const noexcept { return tile_size_; }

private:
    int width_{0};
    int height_{0};
    float tile_size_{16.0f};
    float tier_height_px_{12.0f};
    std::vector<TileCell> cells_;
};

struct SolidObstacle {
    math::Vec2 center{};
    math::Vec2 half_extents{};
    std::uint8_t min_tier{0};
    std::uint8_t max_tier{6};
};

struct ObliqueMoveRequest {
    math::Vec3 position{};
    math::Vec2 half_extents{5.0f, 4.0f};
    math::Vec2 delta_xy{};
    bool climb_requested{false};
    bool has_stamina{true};
    std::span<const SolidObstacle> obstacles{};
};

struct ObliqueMoveResult {
    math::Vec3 position{};
    std::uint8_t elevation_tier{0};
    bool blocked_x{false};
    bool blocked_y{false};
    bool climbed{false};
    bool descended{false};
    std::uint8_t resting_flags{0};
};

struct FlatMoveResult {
    math::Vec2 position{};
    bool blocked_x{false};
    bool blocked_y{false};
};

/// Returns true if an entity footprint at `center` on `tier` intersects any solid obstacle.
[[nodiscard]] bool footprint_overlaps_obstacle(math::Vec2 center,
                                               math::Vec2 half_extents,
                                               std::uint8_t tier,
                                               std::span<const SolidObstacle> obstacles) noexcept;

/// Resolves top-down oblique movement with axis-separated sliding, gentle corner assist,
/// solid obstacle blocking, +1 ledge clambering, and impassable >= +2 cliff blocking.
[[nodiscard]] ObliqueMoveResult move_with_elevation(const ElevationGrid& grid,
                                                    const ObliqueMoveRequest& req) noexcept;

/// Resolves grounded 2D movement inside world bounds against solid obstacles with corner sliding.
[[nodiscard]] FlatMoveResult move_against_obstacles(math::Vec2 pos,
                                                    math::Vec2 half_extents,
                                                    math::Vec2 delta_xy,
                                                    math::Aabb2 world_bounds,
                                                    std::span<const SolidObstacle> obstacles) noexcept;

/// Painter sort key for oblique rendering (larger Y renders in front; higher Z breaks ties).
[[nodiscard]] constexpr float oblique_sort_key(math::Vec3 pos) noexcept {
    return pos.y + pos.z * 0.001f;
}

/// Lightweight grid spatial hash for fast proximity queries (campfires, clues, ravens).
class SpatialHash2D {
public:
    explicit SpatialHash2D(float cell_size = 32.0f) noexcept;

    void clear() noexcept;
    void insert(ecs::EntityId entity, math::Vec2 position);
    void query_radius(math::Vec2 center, float radius, std::vector<ecs::EntityId>& out_results) const;

private:
    struct Entry {
        ecs::EntityId entity{};
        math::Vec2 position{};
        int cell_x{0};
        int cell_y{0};
    };

    float cell_size_{32.0f};
    std::vector<Entry> entries_;
};

} // namespace dorian::physics
