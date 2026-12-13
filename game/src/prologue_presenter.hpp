#pragma once

#include "dorian/assets/sprite_atlas.hpp"
#include "dorian/core/rng.hpp"
#include "dorian/gameplay/prologue_scene.hpp"
#include "dorian/math/vec.hpp"
#include "dorian/render/pastel_renderer.hpp"
#include "dorian/render/sprite_batch.hpp"

#include <array>
#include <cstddef>
#include <string>

namespace dorian::game {

/// Visual presenter for Prologue ("The Monet Night") on the 480x270 Tactile Pixel-Pastel grid.
class ProloguePresenter {
public:
    static constexpr std::size_t kMistCount = 14U;
    static constexpr std::size_t kMoteCount = 24U;

    bool init(const assets::SpriteAtlas& atlas, std::string& out_error);
    void reset_visuals() noexcept;
    void update_visuals(const gameplay::PrologueScene& scene,
                        float dt_sec,
                        float alpha = 1.0f) noexcept;

    void build_batch(const gameplay::PrologueScene& scene,
                     const assets::SpriteAtlas& atlas,
                     render::SpriteBatchQueue& batch,
                     float alpha,
                     float snap_scale = 1.0f) const noexcept;

    void sync_frame_params(const gameplay::PrologueScene& scene,
                           render::FrameParams& params,
                           float alpha,
                           float transition_fade = 0.0f,
                           float snap_scale = 1.0f) const noexcept;

private:
    struct MistWisp {
        float x{0.0f};
        float y{0.0f};
        float vx{0.0f};
    };

    struct MoonMote {
        float x{0.0f};
        float y{0.0f};
        float vx{0.0f};
        float vy{0.0f};
    };

    struct SpriteIds {
        assets::SpriteId henry_idle{assets::kInvalidSprite};
        assets::SpriteId henry_walk_0{assets::kInvalidSprite};
        assets::SpriteId henry_walk_1{assets::kInvalidSprite};
        assets::SpriteId henry_crouch{assets::kInvalidSprite};
        assets::SpriteId henry_breath{assets::kInvalidSprite};

        assets::SpriteId sedan_closed{assets::kInvalidSprite};
        assets::SpriteId sedan_open_trunk{assets::kInvalidSprite};
        assets::SpriteId road_guardrail{assets::kInvalidSprite};
        assets::SpriteId scrub_bush{assets::kInvalidSprite};
        assets::SpriteId trunk_tools{assets::kInvalidSprite};

        assets::SpriteId road_gravel_0{assets::kInvalidSprite};
        assets::SpriteId road_gravel_1{assets::kInvalidSprite};
        assets::SpriteId road_shoulder_n{assets::kInvalidSprite};
        assets::SpriteId road_shoulder_s{assets::kInvalidSprite};
        assets::SpriteId road_dash{assets::kInvalidSprite};
        assets::SpriteId verge_plain_0{assets::kInvalidSprite};
        assets::SpriteId verge_plain_1{assets::kInvalidSprite};
        assets::SpriteId headlight_cone{assets::kInvalidSprite};
        assets::SpriteId mist_wisp{assets::kInvalidSprite};
        assets::SpriteId moon_mote{assets::kInvalidSprite};
    };

    math::Vec2 compute_camera(const gameplay::PrologueScene& scene, float alpha) const noexcept;

    SpriteIds ids_{};
    core::SeededRng rng_{0x9010602026ULL};
    math::Vec2 camera_pos_{};
    bool camera_initialized_{false};

    std::array<MistWisp, kMistCount> mist_{};
    std::array<MoonMote, kMoteCount> motes_{};
};

} // namespace dorian::game
