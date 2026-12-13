#pragma once

#include "dorian/assets/sprite_atlas.hpp"
#include "dorian/core/rng.hpp"
#include "dorian/input/input_state.hpp"
#include "dorian/math/vec.hpp"
#include "dorian/physics/oblique_world.hpp"
#include "dorian/render/sprite_batch.hpp"

#include <array>
#include <cstdint>
#include <string>

namespace dorian::game {

struct SceneLighting {
    math::Vec2 camera_pos{};
    math::Vec2 fire_screen_px{};
    float fire_radius_px{92.0f};
    float fire_intensity{1.0f};
    math::Vec2 dhurwin_screen_px{};
    float dhurwin_radius_px{34.0f};
    float call_dhurwin_pulse{0.0f};
    float elapsed_sec{0.0f};
};

/// 1-screen playable Phase 2 proof-of-concept: "Campfire on the Snow Ridge".
class CampfireScene {
public:
    static constexpr int kGridCols = 30;
    static constexpr int kGridRows = 19;
    static constexpr float kTileSize = 16.0f;
    static constexpr float kTierHeightPx = 12.0f;
    static constexpr std::size_t kSnowCount = 64U;
    static constexpr std::size_t kEmberCount = 16U;

    bool init(const assets::SpriteAtlas& atlas, std::string& out_error);
    void fixed_update(const input::InputState& input, float dt_sec) noexcept;

    void build_batch(const assets::SpriteAtlas& atlas,
                     render::SpriteBatchQueue& batch,
                     float alpha) const noexcept;

    [[nodiscard]] SceneLighting lighting(float alpha) const noexcept;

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
        float max_life{1.0f};
        float drift{0.0f};
    };

    struct SpriteIds {
        assets::SpriteId henry_idle_0{assets::kInvalidSprite};
        assets::SpriteId henry_idle_1{assets::kInvalidSprite};
        assets::SpriteId henry_walk_0{assets::kInvalidSprite};
        assets::SpriteId henry_walk_1{assets::kInvalidSprite};
        assets::SpriteId henry_climb{assets::kInvalidSprite};
        assets::SpriteId dhurwin_sit_0{assets::kInvalidSprite};
        assets::SpriteId dhurwin_sit_1{assets::kInvalidSprite};
        assets::SpriteId campfire[4]{};
        assets::SpriteId pine_tall{assets::kInvalidSprite};
        assets::SpriteId pine_small{assets::kInvalidSprite};
        assets::SpriteId snow_top_0{assets::kInvalidSprite};
        assets::SpriteId snow_top_1{assets::kInvalidSprite};
        assets::SpriteId snow_warm{assets::kInvalidSprite};
        assets::SpriteId snow_edge_n_0{assets::kInvalidSprite};
        assets::SpriteId snow_edge_n_1{assets::kInvalidSprite};
        assets::SpriteId snow_edge_e_0{assets::kInvalidSprite};
        assets::SpriteId snow_edge_e_1{assets::kInvalidSprite};
        assets::SpriteId cliff_face[3]{};
        assets::SpriteId cliff_east_end{assets::kInvalidSprite};
        assets::SpriteId stone_steps{assets::kInvalidSprite};
        assets::SpriteId log_bench{assets::kInvalidSprite};
        assets::SpriteId cairn_small{assets::kInvalidSprite};
        assets::SpriteId cairn_tall{assets::kInvalidSprite};
        assets::SpriteId boulder_snow{assets::kInvalidSprite};
        assets::SpriteId grass_tuft{assets::kInvalidSprite};
        assets::SpriteId footprints{assets::kInvalidSprite};
        assets::SpriteId fire_halo{assets::kInvalidSprite};
        assets::SpriteId dhurwin_aura{assets::kInvalidSprite};
        assets::SpriteId hint_chalk{assets::kInvalidSprite};
        assets::SpriteId snowflake_sm{assets::kInvalidSprite};
        assets::SpriteId snowflake_lg{assets::kInvalidSprite};
        assets::SpriteId ember_spark{assets::kInvalidSprite};
    };

    void setup_terrain() noexcept;
    void respawn_ember(Ember& e) noexcept;

    physics::ElevationGrid grid_{kGridCols, kGridRows, kTileSize, kTierHeightPx};
    core::SeededRng rng_{0xD0A1A42026ULL};
    SpriteIds ids_{};

    // Henry state (prev + curr for smooth alpha interpolation)
    math::Vec3 henry_prev_{};
    math::Vec3 henry_pos_{};
    bool henry_facing_left_{false};
    bool henry_moving_{false};
    bool henry_climbing_{false};
    float henry_anim_t_{0.0f};

    // Landmark anchors
    math::Vec3 fire_pos_{232.0f, 180.0f, 12.0f};
    math::Vec3 dhurwin_pos_{272.0f, 174.0f, 12.0f};
    float call_pulse_{0.0f};
    float elapsed_sec_{0.0f};

    std::array<Snowflake, kSnowCount> snow_{};
    std::array<Ember, kEmberCount> embers_{};
};

} // namespace dorian::game
