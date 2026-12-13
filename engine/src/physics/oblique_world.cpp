#include "dorian/physics/oblique_world.hpp"

#include <algorithm>
#include <cmath>

namespace dorian::physics {

namespace {

int world_to_tile(float coord, float tile_size) noexcept {
    return static_cast<int>(std::floor(coord / tile_size));
}

bool footprint_can_occupy(const ElevationGrid& grid, math::Vec2 center, math::Vec2 half_extents,
                          std::uint8_t current_tier, bool can_climb_one) noexcept {
    const math::Aabb2 box = math::Aabb2::from_center(center, half_extents);
    const int min_tx = world_to_tile(box.min_x, grid.tile_size());
    const int max_tx = world_to_tile(box.max_x - 1e-4f, grid.tile_size());
    const int min_ty = world_to_tile(box.min_y, grid.tile_size());
    const int max_ty = world_to_tile(box.max_y - 1e-4f, grid.tile_size());

    for (int ty = min_ty; ty <= max_ty; ++ty) {
        for (int tx = min_tx; tx <= max_tx; ++tx) {
            const TileCell cell = grid.tile_at(tx, ty);
            if (has_flag(cell.flags, TileFlag::Blocked)) {
                return false;
            }
            const int delta = static_cast<int>(cell.elevation) - static_cast<int>(current_tier);
            if (delta >= 2) {
                return false;
            }
            if (delta == 1 && !can_climb_one) {
                return false;
            }
        }
    }
    return true;
}

} // namespace

ElevationGrid::ElevationGrid(int width, int height, float tile_size, float tier_height_px)
    : width_(width > 0 ? width : 1),
      height_(height > 0 ? height : 1),
      tile_size_(tile_size > 0.0f ? tile_size : 16.0f),
      tier_height_px_(tier_height_px > 0.0f ? tier_height_px : 12.0f),
      cells_(static_cast<std::size_t>(width_) * static_cast<std::size_t>(height_)) {}

void ElevationGrid::set_tile(int tx, int ty, std::uint8_t elevation, std::uint8_t flags) noexcept {
    if (tx < 0 || ty < 0 || tx >= width_ || ty >= height_) {
        return;
    }
    const auto idx = static_cast<std::size_t>(ty) * static_cast<std::size_t>(width_) +
                     static_cast<std::size_t>(tx);
    cells_[idx] = TileCell{std::min(elevation, kMaxElevationTier), flags};
}

TileCell ElevationGrid::tile_at(int tx, int ty) const noexcept {
    if (tx < 0 || ty < 0 || tx >= width_ || ty >= height_) {
        // Out-of-bounds is treated as an impassable boundary cliff
        return TileCell{kMaxElevationTier, static_cast<std::uint8_t>(TileFlag::Blocked)};
    }
    const auto idx = static_cast<std::size_t>(ty) * static_cast<std::size_t>(width_) +
                     static_cast<std::size_t>(tx);
    return cells_[idx];
}

TileCell ElevationGrid::sample_world(math::Vec2 world_pos) const noexcept {
    return tile_at(world_to_tile(world_pos.x, tile_size_), world_to_tile(world_pos.y, tile_size_));
}

ObliqueMoveResult move_with_elevation(const ElevationGrid& grid,
                                      const ObliqueMoveRequest& req) noexcept {
    const TileCell start_cell = grid.sample_world(req.position.xy());
    const std::uint8_t start_tier = start_cell.elevation;
    const bool can_climb = req.climb_requested && req.has_stamina;

    math::Vec2 pos = req.position.xy();
    ObliqueMoveResult result{};

    // Axis-separated movement: X first, then Y, for smooth wall/cliff sliding
    if (req.delta_xy.x != 0.0f) {
        const math::Vec2 candidate_x{pos.x + req.delta_xy.x, pos.y};
        if (footprint_can_occupy(grid, candidate_x, req.half_extents, start_tier, can_climb)) {
            pos.x = candidate_x.x;
        } else {
            result.blocked_x = true;
        }
    }

    if (req.delta_xy.y != 0.0f) {
        const math::Vec2 candidate_y{pos.x, pos.y + req.delta_xy.y};
        if (footprint_can_occupy(grid, candidate_y, req.half_extents, start_tier, can_climb)) {
            pos.y = candidate_y.y;
        } else {
            result.blocked_y = true;
        }
    }

    const TileCell end_cell = grid.sample_world(pos);
    result.elevation_tier = end_cell.elevation;
    result.resting_flags = end_cell.flags;
    result.climbed = end_cell.elevation > start_tier;
    result.descended = end_cell.elevation < start_tier;
    result.position = {pos.x, pos.y, grid.z_for_tier(end_cell.elevation)};
    return result;
}

SpatialHash2D::SpatialHash2D(float cell_size) noexcept
    : cell_size_(cell_size > 0.0f ? cell_size : 32.0f) {}

void SpatialHash2D::clear() noexcept { entries_.clear(); }

void SpatialHash2D::insert(ecs::EntityId entity, math::Vec2 position) {
    entries_.push_back(Entry{
        entity,
        position,
        world_to_tile(position.x, cell_size_),
        world_to_tile(position.y, cell_size_),
    });
}

void SpatialHash2D::query_radius(math::Vec2 center, float radius,
                                 std::vector<ecs::EntityId>& out_results) const {
    out_results.clear();
    if (radius < 0.0f) {
        return;
    }
    const int min_cx = world_to_tile(center.x - radius, cell_size_);
    const int max_cx = world_to_tile(center.x + radius, cell_size_);
    const int min_cy = world_to_tile(center.y - radius, cell_size_);
    const int max_cy = world_to_tile(center.y + radius, cell_size_);
    const float r_sq = radius * radius;

    // shortcut: flat vector scan filtered by cell bounds (zero heap allocations on clear/reuse);
    // upgrade to bucketed hash map only if active proximity entities exceed ~500 per scene.
    for (const Entry& e : entries_) {
        if (e.cell_x < min_cx || e.cell_x > max_cx || e.cell_y < min_cy || e.cell_y > max_cy) {
            continue;
        }
        if ((e.position - center).length_sq() <= r_sq) {
            out_results.push_back(e.entity);
        }
    }
}

} // namespace dorian::physics
