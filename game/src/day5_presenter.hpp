#pragma once

#include "dorian/assets/sprite_atlas.hpp"
#include "dorian/core/rng.hpp"
#include "dorian/gameplay/day5_slice.hpp"
#include "dorian/math/vec.hpp"
#include "dorian/render/pastel_renderer.hpp"
#include "dorian/render/sprite_batch.hpp"

#include <array>
#include <cstddef>
#include <string>

namespace dorian::game {

/// Visual presenter for Day5Slice: maps headless gameplay state to the 5-pass PastelRenderer.
class Day5Presenter {
public:
    static constexpr std::size_t kSnowCount = 72U;
    static constexpr std::size_t kEmberCount = 18U;
    static constexpr std::size_t kFootprintHistory = 20U;

    bool init(const assets::SpriteAtlas& atlas, std::string& out_error);
    void reset_visuals() noexcept;
    void update_visuals(const gameplay::Day5Slice& slice,
                        float dt_sec,
                        float alpha = 1.0f) noexcept;

    void build_batch(const gameplay::Day5Slice& slice,
                     const assets::SpriteAtlas& atlas,
                     render::SpriteBatchQueue& batch,
                     float alpha,
                     float snap_scale = 1.0f) const noexcept;

    void sync_frame_params(const gameplay::Day5Slice& slice,
                           render::FrameParams& params,
                           float alpha,
                           float snap_scale = 1.0f) const noexcept;

private:
    struct Snowflake {
        float x{0.0f};
        float y{0.0f};
        float vx{0.0f};
        float vy{0.0f};
        bool large{false};
    };

    struct Ember {
        float x{0.0f};
        float y{0.0f};
        float life{0.0f};
        float max_life{1.2f};
        float drift{0.0f};
    };

    struct SpriteIds {
        assets::SpriteId henry_idle_0{assets::kInvalidSprite};
        assets::SpriteId henry_walk_0{assets::kInvalidSprite};
        assets::SpriteId henry_walk_1{assets::kInvalidSprite};
        assets::SpriteId henry_climb{assets::kInvalidSprite};
        assets::SpriteId henry_shiver{assets::kInvalidSprite};
        assets::SpriteId henry_flint{assets::kInvalidSprite};

        assets::SpriteId dhurwin_idle{assets::kInvalidSprite};
        assets::SpriteId dhurwin_walk{assets::kInvalidSprite};
        assets::SpriteId dhurwin_point{assets::kInvalidSprite};
        assets::SpriteId dhurwin_sit{assets::kInvalidSprite};

        assets::SpriteId pine_tall{assets::kInvalidSprite};
        assets::SpriteId pine_small{assets::kInvalidSprite};
        assets::SpriteId spruce_windbreak{assets::kInvalidSprite};
        assets::SpriteId log_bridge{assets::kInvalidSprite};
        assets::SpriteId birch_bark{assets::kInvalidSprite};
        assets::SpriteId deadfall_twigs{assets::kInvalidSprite};
        assets::SpriteId firepit_unlit{assets::kInvalidSprite};
        assets::SpriteId firepit_lit_0{assets::kInvalidSprite};
        assets::SpriteId firepit_lit_1{assets::kInvalidSprite};
        assets::SpriteId cairn_hint{assets::kInvalidSprite};
        assets::SpriteId stump_hint{assets::kInvalidSprite};
        assets::SpriteId raven_perched{assets::kInvalidSprite};

        assets::SpriteId snow_top_0{assets::kInvalidSprite};
        assets::SpriteId snow_top_1{assets::kInvalidSprite};
        assets::SpriteId snow_edge_n_0{assets::kInvalidSprite};
        assets::SpriteId snow_edge_n_1{assets::kInvalidSprite};
        assets::SpriteId snow_edge_e_0{assets::kInvalidSprite};
        assets::SpriteId snow_edge_e_1{assets::kInvalidSprite};
        assets::SpriteId cliff_face[3]{};
        assets::SpriteId cliff_east_end{assets::kInvalidSprite};
        assets::SpriteId stone_steps{assets::kInvalidSprite};
        assets::SpriteId boulder_snow{assets::kInvalidSprite};
        assets::SpriteId grass_tuft{assets::kInvalidSprite};
        assets::SpriteId footprints{assets::kInvalidSprite};

        assets::SpriteId fire_halo{assets::kInvalidSprite};
        assets::SpriteId dhurwin_aura{assets::kInvalidSprite};
        assets::SpriteId hint_chalk{assets::kInvalidSprite};
        assets::SpriteId snowflake_sm{assets::kInvalidSprite};
        assets::SpriteId snowflake_lg{assets::kInvalidSprite};
        assets::SpriteId ember_spark{assets::kInvalidSprite};
        assets::SpriteId dust_mote{assets::kInvalidSprite};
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
        bool extra_stair_drop{false};
    };

    static constexpr std::size_t kTerrainCellCount =
        static_cast<std::size_t>(gameplay::Day5Slice::kGridCols) *
        static_cast<std::size_t>(gameplay::Day5Slice::kGridRows);

    void ensure_terrain_cache(const gameplay::Day5Slice& slice) const noexcept;
    math::Vec2 compute_camera(const gameplay::Day5Slice& slice, float alpha) const noexcept;
    void respawn_ember(Ember& e, math::Vec3 fire_pos) noexcept;

    SpriteIds ids_{};
    mutable std::array<TerrainCellVisual, kTerrainCellCount> terrain_cache_{};
    mutable bool terrain_cached_{false};
    core::SeededRng rng_{0xD5F0572026ULL};
    math::Vec2 camera_pos_{};
    math::Vec2 lookout_offset_{0.0f, -12.0f};
    bool camera_initialized_{false};

    std::array<Snowflake, kSnowCount> snow_{};
    std::array<Ember, kEmberCount> embers_{};
    std::array<math::Vec3, kFootprintHistory> henry_tracks_{};
    std::size_t track_count_{0U};
    std::size_t track_cursor_{0U};
    math::Vec3 last_track_pos_{};
};

} // namespace dorian::game
