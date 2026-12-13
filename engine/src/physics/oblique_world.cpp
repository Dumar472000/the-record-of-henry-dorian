#include "dorian/physics/oblique_world.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace dorian::physics {

namespace {

constexpr int kMaxGridDimension = 2048;

int world_to_tile(float coord, float tile_size) noexcept {
    if (!std::isfinite(coord)) {
        return std::numeric_limits<int>::min();
    }
    return static_cast<int>(std::floor(coord / tile_size));
}

} // namespace

bool footprint_overlaps_obstacle(math::Vec2 center,
                                 math::Vec2 half_extents,
                                 std::uint8_t tier,
                                 std::span<const SolidObstacle> obstacles) noexcept {
    if (obstacles.empty()) {
        return false;
    }
    const math::Vec2 safe_extents{
        (std::isfinite(half_extents.x) && half_extents.x > 0.0f) ? half_extents.x : 0.0f,
        (std::isfinite(half_extents.y) && half_extents.y > 0.0f) ? half_extents.y : 0.0f,
    };
    const math::Aabb2 box = math::Aabb2::from_center(center, safe_extents);
    for (const SolidObstacle& obs : obstacles) {
        if (tier < obs.min_tier || tier > obs.max_tier) {
            continue;
        }
        const math::Aabb2 ob = math::Aabb2::from_center(obs.center, obs.half_extents);
        if (box.overlaps(ob)) {
            return true;
        }
    }
    return false;
}

namespace {

bool footprint_can_occupy(const ElevationGrid& grid,
                          math::Vec2 center,
                          math::Vec2 half_extents,
                          std::uint8_t current_tier,
                          bool can_climb_one,
                          std::span<const SolidObstacle> obstacles) noexcept {
    if (!std::isfinite(center.x) || !std::isfinite(center.y)) {
        return false;
    }
    const math::Vec2 safe_extents{
        (std::isfinite(half_extents.x) && half_extents.x > 0.0f) ? half_extents.x : 0.0f,
        (std::isfinite(half_extents.y) && half_extents.y > 0.0f) ? half_extents.y : 0.0f,
    };
    const math::Aabb2 box = math::Aabb2::from_center(center, safe_extents);
    const int min_tx = world_to_tile(box.min_x, grid.tile_size());
    const int max_tx = std::max(min_tx, world_to_tile(box.max_x - 1e-4f, grid.tile_size()));
    const int min_ty = world_to_tile(box.min_y, grid.tile_size());
    const int max_ty = std::max(min_ty, world_to_tile(box.max_y - 1e-4f, grid.tile_size()));

    std::uint8_t max_touched_tier = current_tier;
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
            max_touched_tier = std::max(max_touched_tier, cell.elevation);
        }
    }

    const std::uint8_t sample_tier = grid.sample_world(center).elevation;
    if (footprint_overlaps_obstacle(center, safe_extents, sample_tier, obstacles)) {
        return false;
    }
    if (max_touched_tier != sample_tier &&
        footprint_overlaps_obstacle(center, safe_extents, max_touched_tier, obstacles)) {
        return false;
    }
    return true;
}

} // namespace

ElevationGrid::ElevationGrid(int width, int height, float tile_size, float tier_height_px)
    : width_(std::clamp(width, 1, kMaxGridDimension)),
      height_(std::clamp(height, 1, kMaxGridDimension)),
      tile_size_((std::isfinite(tile_size) && tile_size > 0.0f) ? tile_size : 16.0f),
      tier_height_px_((std::isfinite(tier_height_px) && tier_height_px > 0.0f) ? tier_height_px
                                                                               : 12.0f),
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
    std::uint8_t current_tier = start_tier;
    bool can_climb = req.climb_requested && req.has_stamina;

    math::Vec2 pos = req.position.xy();
    ObliqueMoveResult result{};

    // Axis-separated movement: X first, then re-sample elevation before Y so diagonal
    // movement cannot step down on X and then teleport up a sheer cliff on Y (or climb +2 in one tick).
    const bool has_x = std::isfinite(req.delta_xy.x) && req.delta_xy.x != 0.0f;
    const bool has_y = std::isfinite(req.delta_xy.y) && req.delta_xy.y != 0.0f;

    if (has_x) {
        const math::Vec2 candidate_x{pos.x + req.delta_xy.x, pos.y};
        if (footprint_can_occupy(grid, candidate_x, req.half_extents, current_tier, can_climb, req.obstacles)) {
            pos.x = candidate_x.x;
            const std::uint8_t after_x_tier = grid.sample_world(pos).elevation;
            if (after_x_tier > current_tier) {
                can_climb = false; // At most +1 tier climb per fixed tick
            }
            current_tier = after_x_tier;
        } else {
            result.blocked_x = true;
            // Gentle corner-slide assist on pure cardinal X push when grazing an obstacle edge
            if (!has_y && std::fabs(req.delta_xy.x) <= 2.5f && req.half_extents.x > 0.0f) {
                const float nudge = std::fabs(req.delta_xy.x) * 0.75f;
                const math::Vec2 probe_up{candidate_x.x, pos.y - 4.0f};
                const math::Vec2 probe_dn{candidate_x.x, pos.y + 4.0f};
                const bool up_clear = footprint_can_occupy(
                    grid, probe_up, req.half_extents, current_tier, can_climb, req.obstacles);
                const bool dn_clear = footprint_can_occupy(
                    grid, probe_dn, req.half_extents, current_tier, can_climb, req.obstacles);
                if (up_clear && !dn_clear &&
                    footprint_can_occupy(grid, {pos.x, pos.y - nudge}, req.half_extents,
                                         current_tier, can_climb, req.obstacles)) {
                    pos.y -= nudge;
                } else if (dn_clear && !up_clear &&
                           footprint_can_occupy(grid, {pos.x, pos.y + nudge}, req.half_extents,
                                                current_tier, can_climb, req.obstacles)) {
                    pos.y += nudge;
                }
            }
        }
    }

    if (has_y) {
        const math::Vec2 candidate_y{pos.x, pos.y + req.delta_xy.y};
        if (footprint_can_occupy(grid, candidate_y, req.half_extents, current_tier, can_climb, req.obstacles)) {
            pos.y = candidate_y.y;
        } else {
            result.blocked_y = true;
            // Gentle corner-slide assist on pure cardinal Y push when grazing an obstacle edge
            if (!has_x && std::fabs(req.delta_xy.y) <= 2.5f && req.half_extents.y > 0.0f) {
                const float nudge = std::fabs(req.delta_xy.y) * 0.75f;
                const math::Vec2 probe_lt{pos.x - 4.0f, candidate_y.y};
                const math::Vec2 probe_rt{pos.x + 4.0f, candidate_y.y};
                const bool lt_clear = footprint_can_occupy(
                    grid, probe_lt, req.half_extents, current_tier, can_climb, req.obstacles);
                const bool rt_clear = footprint_can_occupy(
                    grid, probe_rt, req.half_extents, current_tier, can_climb, req.obstacles);
                if (lt_clear && !rt_clear &&
                    footprint_can_occupy(grid, {pos.x - nudge, pos.y}, req.half_extents,
                                         current_tier, can_climb, req.obstacles)) {
                    pos.x -= nudge;
                } else if (rt_clear && !lt_clear &&
                           footprint_can_occupy(grid, {pos.x + nudge, pos.y}, req.half_extents,
                                                current_tier, can_climb, req.obstacles)) {
                    pos.x += nudge;
                }
            }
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

FlatMoveResult move_against_obstacles(math::Vec2 pos,
                                      math::Vec2 half_extents,
                                      math::Vec2 delta_xy,
                                      math::Aabb2 world_bounds,
                                      std::span<const SolidObstacle> obstacles) noexcept {
    FlatMoveResult res{};
    auto can_stand = [&](math::Vec2 p) noexcept -> bool {
        if (!std::isfinite(p.x) || !std::isfinite(p.y)) {
            return false;
        }
        if (p.x - half_extents.x < world_bounds.min_x ||
            p.x + half_extents.x > world_bounds.max_x ||
            p.y - half_extents.y < world_bounds.min_y ||
            p.y + half_extents.y > world_bounds.max_y) {
            return false;
        }
        return !footprint_overlaps_obstacle(p, half_extents, 0U, obstacles);
    };

    const bool has_x = std::isfinite(delta_xy.x) && delta_xy.x != 0.0f;
    const bool has_y = std::isfinite(delta_xy.y) && delta_xy.y != 0.0f;

    if (has_x) {
        const math::Vec2 cx{pos.x + delta_xy.x, pos.y};
        if (can_stand(cx)) {
            pos.x = cx.x;
        } else {
            res.blocked_x = true;
            if (!has_y && std::fabs(delta_xy.x) <= 2.5f) {
                const float nudge = std::fabs(delta_xy.x) * 0.75f;
                const bool up_ok = can_stand({cx.x, pos.y - 4.0f});
                const bool dn_ok = can_stand({cx.x, pos.y + 4.0f});
                if (up_ok && !dn_ok && can_stand({pos.x, pos.y - nudge})) {
                    pos.y -= nudge;
                } else if (dn_ok && !up_ok && can_stand({pos.x, pos.y + nudge})) {
                    pos.y += nudge;
                }
            }
        }
    }

    if (has_y) {
        const math::Vec2 cy{pos.x, pos.y + delta_xy.y};
        if (can_stand(cy)) {
            pos.y = cy.y;
        } else {
            res.blocked_y = true;
            if (!has_x && std::fabs(delta_xy.y) <= 2.5f) {
                const float nudge = std::fabs(delta_xy.y) * 0.75f;
                const bool lt_ok = can_stand({pos.x - 4.0f, cy.y});
                const bool rt_ok = can_stand({pos.x + 4.0f, cy.y});
                if (lt_ok && !rt_ok && can_stand({pos.x - nudge, pos.y})) {
                    pos.x -= nudge;
                } else if (rt_ok && !lt_ok && can_stand({pos.x + nudge, pos.y})) {
                    pos.x += nudge;
                }
            }
        }
    }

    res.position = pos;
    return res;
}

SpatialHash2D::SpatialHash2D(float cell_size) noexcept
    : cell_size_((std::isfinite(cell_size) && cell_size > 0.0f) ? cell_size : 32.0f) {}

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
    if (!std::isfinite(radius) || radius < 0.0f) {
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
