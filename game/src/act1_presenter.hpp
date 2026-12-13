#pragma once

#include "dorian/assets/sprite_atlas.hpp"
#include "dorian/core/rng.hpp"
#include "dorian/gameplay/act1_hollow_scene.hpp"
#include "dorian/math/vec.hpp"
#include "dorian/render/pastel_renderer.hpp"
#include "dorian/render/sprite_batch.hpp"

#include <array>
#include <cstddef>
#include <string>

namespace dorian::game {

/// Visual presenter for Act I ("Hollow of the Ravens" — Days 1-4) on the 480x270 grid.
class Act1Presenter {
public:
    static constexpr std::size_t kSnowCount = 78U;
    static constexpr std::size_t kFootprintHistory = 20U;

    bool init(const assets::SpriteAtlas& atlas, std::string& out_error);
    void reset_visuals() noexcept;
    void update_visuals(const gameplay::Act1HollowScene& scene,
                        float dt_sec,
                        float alpha = 1.0f) noexcept;

    void build_batch(const gameplay::Act1HollowScene& scene,
                     const assets::SpriteAtlas& atlas,
                     render::SpriteBatchQueue& batch,
                     float alpha,
                     float snap_scale = 1.0f) const noexcept;

    void sync_frame_params(const gameplay::Act1HollowScene& scene,
                           render::FrameParams& params,
                           float alpha,
                           float transition_fade = 0.0f,
                           float snap_scale = 1.0f) const noexcept;

private:
    struct Snowflake {
        float x{0.0f};
        float y{0.0f};
        float vx{0.0f};
        float vy{0.0f};
        bool large{false};
    };

    struct SpriteIds {
        assets::SpriteId henry_bare_idle{assets::kInvalidSprite};
        assets::SpriteId henry_bare_walk_0{assets::kInvalidSprite};
        assets::SpriteId henry_bare_walk_1{assets::kInvalidSprite};
        assets::SpriteId henry_bare_climb{assets::kInvalidSprite};

        assets::SpriteId henry_wrap_idle{assets::kInvalidSprite};
        assets::SpriteId henry_wrap_walk_0{assets::kInvalidSprite};
        assets::SpriteId henry_wrap_walk_1{assets::kInvalidSprite};
        assets::SpriteId henry_wrap_climb{assets::kInvalidSprite};
        assets::SpriteId henry_wrap_flint{assets::kInvalidSprite};

        assets::SpriteId raven_peck{assets::kInvalidSprite};
        assets::SpriteId raven_fly{assets::kInvalidSprite};
        assets::SpriteId snow_rabbit_burrow{assets::kInvalidSprite};
        assets::SpriteId wraps_bundle{assets::kInvalidSprite};
        assets::SpriteId fallen_spruce{assets::kInvalidSprite};
        assets::SpriteId ice_crag{assets::kInvalidSprite};

        assets::SpriteId snow_top_0{assets::kInvalidSprite};
        assets::SpriteId snow_top_1{assets::kInvalidSprite};
        assets::SpriteId snow_edge_n_0{assets::kInvalidSprite};
        assets::SpriteId snow_edge_n_1{assets::kInvalidSprite};
        assets::SpriteId snow_edge_e_0{assets::kInvalidSprite};
        assets::SpriteId snow_edge_e_1{assets::kInvalidSprite};
        assets::SpriteId cliff_face[3]{};
        assets::SpriteId cliff_east_end{assets::kInvalidSprite};
        assets::SpriteId stone_steps{assets::kInvalidSprite};
        assets::SpriteId footprints{assets::kInvalidSprite};
        assets::SpriteId blood_trail_0{assets::kInvalidSprite};
        assets::SpriteId blood_trail_1{assets::kInvalidSprite};
        assets::SpriteId cold_firepit{assets::kInvalidSprite};
        assets::SpriteId cold_twigs{assets::kInvalidSprite};
        assets::SpriteId snowflake_sm{assets::kInvalidSprite};
        assets::SpriteId snowflake_lg{assets::kInvalidSprite};
    };

    struct TerrainCellVisual {
        float z{0.0f};
        assets::SpriteId top_id{assets::kInvalidSprite};
        assets::SpriteId north_edge_id{assets::kInvalidSprite};
        assets::SpriteId east_edge_id{assets::kInvalidSprite};
        assets::SpriteId cliff_ids[2]{assets::kInvalidSprite, assets::kInvalidSprite};
        std::uint8_t flank_rows{0U};
        std::uint8_t cliff_rows{0U};
        bool playable{false};
        bool stair_drop{false};
    };

    static constexpr std::size_t kTerrainCellCount =
        static_cast<std::size_t>(gameplay::Act1HollowScene::kGridCols) *
        static_cast<std::size_t>(gameplay::Act1HollowScene::kGridRows);

    void ensure_terrain_cache(const gameplay::Act1HollowScene& scene) const noexcept;
    math::Vec2 compute_camera(const gameplay::Act1HollowScene& scene, float alpha) const noexcept;

    SpriteIds ids_{};
    mutable std::array<TerrainCellVisual, kTerrainCellCount> terrain_cache_{};
    mutable bool terrain_cached_{false};
    core::SeededRng rng_{0xAC710F057ULL};
    math::Vec2 camera_pos_{};
    math::Vec2 lookout_offset_{0.0f, -14.0f};
    bool camera_initialized_{false};

    std::array<Snowflake, kSnowCount> snow_{};
    std::array<math::Vec3, kFootprintHistory> henry_tracks_{};
    std::size_t track_count_{0U};
    std::size_t track_cursor_{0U};
    math::Vec3 last_track_pos_{};
};

} // namespace dorian::game
