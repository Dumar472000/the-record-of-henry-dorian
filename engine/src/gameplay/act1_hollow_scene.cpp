#include "dorian/gameplay/act1_hollow_scene.hpp"

#include <algorithm>
#include <cmath>

namespace dorian::gameplay {

namespace {

float dist_xy(math::Vec3 a, math::Vec3 b) noexcept {
    return (a.xy() - b.xy()).length();
}

} // namespace

Act1HollowScene::Act1HollowScene() {
    reset();
}

bool Act1HollowScene::is_playable_tile(int tx, int ty) const noexcept {
    // Tier 2: Exposed Wind-Scoured Snow Shelf (Snow Rabbit Burrow)
    if (ty >= 9 && ty <= 15 && tx >= 30 && tx <= 46) {
        return true;
    }
    // Tier 1: Mid Oblique Snow Terrace (Crimson Trail Switchback)
    if (ty >= 16 && ty <= 21 && tx >= 19 && tx <= 41) {
        return true;
    }
    // Tier 0: Lower Hollow of the Ravens (Fallen Spruce Shelter, Wraps Drift, Cold Firepit)
    if (ty >= 22 && ty <= 34 && tx >= 5 && tx <= 29) {
        return true;
    }
    return false;
}

bool Act1HollowScene::is_stairs_tile(int tx, int ty) const noexcept {
    // Tier 0 -> Tier 1 snow-cut steps
    if (tx >= 22 && tx <= 24 && (ty == 21 || ty == 22)) {
        return true;
    }
    // Tier 1 -> Tier 2 snow-cut steps
    if (tx >= 34 && tx <= 36 && (ty == 15 || ty == 16)) {
        return true;
    }
    return false;
}

void Act1HollowScene::build_hollow_terrain() noexcept {
    using physics::TileFlag;
    for (int ty = 0; ty < kGridRows; ++ty) {
        for (int tx = 0; tx < kGridCols; ++tx) {
            if (!is_playable_tile(tx, ty)) {
                grid_.set_tile(tx, ty, 0U, static_cast<std::uint8_t>(TileFlag::Blocked));
                continue;
            }
            if (ty <= 15) {
                grid_.set_tile(
                    tx,
                    ty,
                    2U,
                    static_cast<std::uint8_t>(TileFlag::ExposedRidge | TileFlag::VantageLookout));
            } else if (ty <= 21) {
                const bool exposed_edge = (tx >= 33);
                const std::uint8_t flags = exposed_edge
                                               ? static_cast<std::uint8_t>(TileFlag::ExposedRidge)
                                               : static_cast<std::uint8_t>(TileFlag::DeepSnow);
                grid_.set_tile(tx, ty, 1U, flags);
            } else {
                const bool sheltered = (tx >= 7 && tx <= 12 && ty >= 28 && ty <= 32) ||
                                       (tx >= 16 && tx <= 20 && ty >= 26 && ty <= 29);
                const std::uint8_t flags = sheltered
                                               ? static_cast<std::uint8_t>(TileFlag::Sheltered)
                                               : static_cast<std::uint8_t>(TileFlag::DeepSnow);
                grid_.set_tile(tx, ty, 0U, flags);
            }
        }
    }
}

void Act1HollowScene::reset() {
    build_hollow_terrain();

    if (external_narrative_ == nullptr) {
        owned_narrative_ = narrative::NarrativeState{};
    }
    active_narrative().set_act(narrative::StoryAct::ActI_WhiteExpanse);

    tuning_ = SurvivalTuning{};
    survival_ = SurvivalState{};
    survival_.warmth = 66.0f;
    survival_.stamina = 88.0f;
    survival_.hunger = 64.0f;
    survival_.dread = 34.0f;
    survival_.last_shelter_pos = shelter_spawn_pos_;

    inventory_ = ForageInventory{};
    firecraft_ = FirecraftState{};

    henry_pos_ = {204.0f, 468.0f, 0.0f};
    henry_prev_ = henry_pos_;
    henry_facing_left_ = false;
    henry_moving_ = false;
    henry_climbing_ = false;
    henry_shivering_ = true;
    henry_anim_t_ = 0.0f;
    step_timer_ = 0.0f;

    ravens_[0] = RavenActor{{228.0f, 462.0f, 0.0f}, {228.0f, 462.0f, 0.0f}, false, 0.0f, 46.0f, -38.0f};
    ravens_[1] = RavenActor{{186.0f, 478.0f, 0.0f}, {186.0f, 478.0f, 0.0f}, false, 0.4f, -38.0f, -44.0f};
    ravens_[2] = RavenActor{{218.0f, 490.0f, 0.0f}, {218.0f, 490.0f, 0.0f}, false, 0.8f, 34.0f, -48.0f};

    twigs_[0] = ColdTwigPickup{{244.0f, 412.0f, 0.0f}, false};
    twigs_[1] = ColdTwigPickup{{340.0f, 474.0f, 0.0f}, false};

    blood_trail_[0] = {368.0f, 384.0f, 0.0f};
    blood_trail_[1] = {376.0f, 326.0f, 12.0f};
    blood_trail_[2] = {464.0f, 304.0f, 12.0f};
    blood_trail_[3] = {560.0f, 272.0f, 12.0f};
    blood_trail_[4] = {584.0f, 218.0f, 24.0f};

    crags_ = {{
        {98.0f, 446.0f, 0.0f},   {114.0f, 526.0f, 0.0f}, {268.0f, 528.0f, 0.0f},
        {422.0f, 494.0f, 0.0f},  {162.0f, 388.0f, 0.0f}, {442.0f, 396.0f, 0.0f},
        {328.0f, 294.0f, 12.0f}, {508.0f, 326.0f, 12.0f}, {626.0f, 304.0f, 12.0f},
        {504.0f, 184.0f, 24.0f}, {676.0f, 178.0f, 24.0f}, {702.0f, 232.0f, 24.0f},
    }};

    wake_caw_fired_ = false;
    ravens_scattered_ = false;
    has_wraps_ = false;
    saw_blood_trail_ = false;
    rabbit_harvested_ = false;
    failed_fire_attempted_ = false;

    shelter_montage_active_ = false;
    day_card_index_ = 0;
    day_card_timer_ = 0.0f;
    completed_ = false;

    journal_open_ = false;
    wind_exposure_ = 0.65f;
    elapsed_sec_ = 0.0f;
    collapse_fade_ = 0.0f;

    active_speaker_.reserve(32U);
    active_line_.reserve(160U);
    context_prompt_.reserve(96U);

    rebuild_obstacles();
    show_speech("Henry", "CAW! CAW!! Ravens at my ankles... back of my skull is throbbing.", 4.8f);
    update_context_prompt();
}

void Act1HollowScene::rebuild_obstacles() noexcept {
    obstacle_count_ = 0U;
    auto push_obs = [&](math::Vec2 center, math::Vec2 half, std::uint8_t tier) noexcept {
        if (obstacle_count_ < kMaxObstacles) {
            obstacles_[obstacle_count_++] = physics::SolidObstacle{center, half, tier, tier};
        }
    };

    // Fallen spruce shelter, cold stone firepit, and snow rabbit burrow
    push_obs({shelter_pos_.x, shelter_pos_.y - 6.0f}, {22.0f, 8.0f}, 0U);
    push_obs({firepit_pos_.x, firepit_pos_.y - 4.0f}, {11.0f, 6.0f}, 0U);
    push_obs({rabbit_pos_.x, rabbit_pos_.y - 4.0f}, {15.0f, 7.0f}, 2U);

    // All 12 frost-encrusted alpine ice crags
    for (const auto& c : crags_) {
        const auto tier = static_cast<std::uint8_t>(std::round(c.z / kTierHeightPx));
        push_obs({c.x, c.y - 5.0f}, {13.0f, 7.0f}, tier);
    }

    // Uncollected tarp & bark wraps bundle
    if (!has_wraps_) {
        push_obs({wraps_pos_.x, wraps_pos_.y - 3.0f}, {10.0f, 5.0f}, 0U);
    }

    // Grounded ravens (become non-blocking once airborne)
    for (const auto& r : ravens_) {
        if (!r.flying) {
            push_obs({r.pos.x, r.pos.y - 2.0f}, {8.0f, 4.0f}, 0U);
        }
    }
}

std::string_view Act1HollowScene::day_card_text() const noexcept {
    switch (day_card_index_) {
        case 1:
            return "DAY 2 -- WIND AGAINST THE SPRUCE ROOTS.";
        case 2:
            return "DAY 3 -- COLD FLINT. STILL NO SPARK.";
        case 3:
            return "DAY 4 -- THE WHITE TAKES EVERYTHING.";
        default:
            return {};
    }
}

void Act1HollowScene::show_speech(std::string_view speaker,
                                  std::string_view line,
                                  float duration_sec) noexcept {
    active_speaker_.assign(speaker);
    active_line_.assign(line);
    speech_timer_ = duration_sec;
}

void Act1HollowScene::update_context_prompt() noexcept {
    context_prompt_.clear();
    if (journal_open_ || shelter_montage_active_ || completed_) {
        return;
    }

    if (firecraft_.active) {
        context_prompt_.assign("Hold [R] Breathe + [F] Strike flint");
        return;
    }

    if (!has_wraps_ && dist_xy(henry_pos_, wraps_pos_) < 32.0f) {
        context_prompt_.assign("[F] Gather torn tarp & bark wraps");
        return;
    }

    if (!rabbit_harvested_ && dist_xy(henry_pos_, rabbit_pos_) < 36.0f) {
        context_prompt_.assign("[F] Tend to the snow rabbit");
        return;
    }

    for (const auto& tw : twigs_) {
        if (!tw.collected && dist_xy(henry_pos_, tw.pos) < 26.0f) {
            context_prompt_.assign("[F] Pick up frost-rimed twigs");
            return;
        }
    }

    if (!failed_fire_attempted_ && dist_xy(henry_pos_, firepit_pos_) < 34.0f) {
        if (inventory_.has_tinder()) {
            context_prompt_.assign("[F] Try to strike a spark");
        } else {
            context_prompt_.assign("Need dry twigs for the stone ring");
        }
        return;
    }

    if (ready_for_shelter_end() && dist_xy(henry_pos_, shelter_pos_) < 38.0f) {
        context_prompt_.assign("[F] Huddle under the fallen spruce");
        return;
    }

    if (survival_.dread > 52.0f) {
        context_prompt_.assign("Hold [R] Deep breath");
    }
}

GameplayAudioCues Act1HollowScene::fixed_update(const input::InputState& input, float dt_sec) {
    GameplayAudioCues cues{};
    if (dt_sec <= 0.0f) {
        return cues;
    }

    using input::Action;
    henry_prev_ = henry_pos_;
    elapsed_sec_ += dt_sec;

    if (!wake_caw_fired_) {
        wake_caw_fired_ = true;
        cues.raven_caw = true;
        active_narrative().set_flag("act1_woke_to_ravens", true);
        active_narrative().record_journal_entry(narrative::JournalEntry{
            "act1_ravens",
            narrative::StoryAct::ActI_WhiteExpanse,
            "Hollow of the Ravens",
            "Woke to black wings snapping at bare ankles in powder snow, a knot behind my "
            "ear, and jagged peaks ringing the hollow.",
            false,
        });
    }

    if (speech_timer_ > 0.0f) {
        speech_timer_ = std::max(0.0f, speech_timer_ - dt_sec);
        if (speech_timer_ <= 0.0f) {
            active_speaker_.clear();
            active_line_.clear();
        }
    }

    if (collapse_fade_ > 0.0f && !shelter_montage_active_) {
        collapse_fade_ = std::max(0.0f, collapse_fade_ - dt_sec * 0.65f);
    }

    // Quiet Days 2-4 parchment montage at the fallen spruce shelter
    if (shelter_montage_active_) {
        henry_moving_ = false;
        henry_climbing_ = false;
        day_card_timer_ += dt_sec;
        collapse_fade_ = std::min(0.92f, collapse_fade_ + dt_sec * 1.6f);

        const bool advance = input.just_pressed(Action::Interact) || (day_card_timer_ >= 1.8f);
        if (advance) {
            day_card_timer_ = 0.0f;
            ++day_card_index_;
            if (day_card_index_ > 3) {
                completed_ = true;
                active_narrative().set_flag("act1_survived_four_days", true);
            }
        }
        update_context_prompt();
        return cues;
    }

    if (input.just_pressed(Action::Journal)) {
        journal_open_ = !journal_open_;
        if (journal_open_) {
            firecraft_.active = false;
        }
    }
    if (journal_open_) {
        henry_moving_ = false;
        henry_climbing_ = false;
        update_context_prompt();
        return cues;
    }

    // Update scattering ravens
    for (auto& r : ravens_) {
        r.prev_pos = r.pos;
        if (r.flying) {
            r.wing_t += dt_sec * 9.0f;
            r.pos.x += r.vx * dt_sec;
            r.pos.y += r.vy * dt_sec;
            r.pos.z += 28.0f * dt_sec;
        }
    }

    // Active solo firecraft attempt (guaranteed trembling failure in Act I)
    if (firecraft_.active) {
        henry_moving_ = false;
        henry_climbing_ = false;

        FirecraftInput fin{};
        fin.deep_breath_held = input.down(Action::DeepBreath);
        fin.dhurwin_guiding = false;
        fin.solo_trembling_lock = true;
        fin.strike_just_pressed = input.just_pressed(Action::Interact);
        fin.warmth = survival_.warmth;
        fin.dread = survival_.dread;

        const auto fres = step_firecraft(firecraft_, inventory_, fin, dt_sec);
        if (fres.failed_trembling) {
            cues.flint_fail = true;
            failed_fire_attempted_ = true;
            active_narrative().set_flag("act1_failed_fire", true);
            active_narrative().record_journal_entry(narrative::JournalEntry{
                "act1_cold_flint",
                narrative::StoryAct::ActI_WhiteExpanse,
                "Cold Flint",
                "My knuckles won't hold still long enough to catch a spark. Wet twigs, numb "
                "thumbs, and wind pulling the smoke flat before it starts.",
                false,
            });
            show_speech("Henry", "My fingers won't bend around the flint. Not even a spark.", 4.2f);
        }
    } else {
        // Movement & oblique elevation climbing
        const math::Vec2 move = input.move_axis();
        henry_moving_ = move.length_sq() > 0.01f;
        const bool climb_held = input.down(Action::Climb) && survival_.stamina > 3.0f;

        if (henry_moving_ && !ravens_scattered_) {
            ravens_scattered_ = true;
            cues.raven_caw = true;
            for (auto& r : ravens_) {
                r.flying = true;
            }
            rebuild_obstacles();
        }

        const auto tile_now = grid_.sample_world(henry_pos_.xy());
        const bool in_deep_snow = physics::has_flag(tile_now.flags, physics::TileFlag::DeepSnow);

        float speed = in_deep_snow ? 48.0f : 66.0f;
        if (bare_state()) speed *= 0.86f;
        if (survival_.frost_tremor_sec > 0.0f) speed *= 0.82f;
        if (survival_.stamina < 12.0f) speed *= 0.72f;

        henry_climbing_ = false;
        if (henry_moving_) {
            if (move.x < -0.1f) henry_facing_left_ = true;
            if (move.x > 0.1f) henry_facing_left_ = false;

            physics::ObliqueMoveRequest req{};
            req.position = henry_pos_;
            req.half_extents = {5.0f, 4.0f};
            req.delta_xy = move * (speed * dt_sec);
            req.climb_requested = climb_held;
            req.has_stamina = survival_.stamina > 3.0f;
            req.obstacles = active_obstacles();

            const auto step_res = physics::move_with_elevation(grid_, req);
            henry_pos_ = step_res.position;
            henry_climbing_ = step_res.climbed;
            henry_anim_t_ += dt_sec * (in_deep_snow ? 4.8f : 6.4f);

            step_timer_ += dt_sec;
            const float cadence = in_deep_snow ? 0.42f : 0.30f;
            if (step_timer_ >= cadence) {
                step_timer_ = 0.0f;
                cues.footstep = true;
                cues.deep_snow_step = in_deep_snow;
            }
        } else {
            henry_anim_t_ = 0.0f;
            step_timer_ = 0.15f;
        }
    }

    // Notice vivid crimson blood trail on snow
    if (!saw_blood_trail_) {
        for (const auto& pt : blood_trail_) {
            if (dist_xy(henry_pos_, pt) < 42.0f) {
                saw_blood_trail_ = true;
                active_narrative().set_flag("act1_saw_blood_trail", true);
                show_speech("Henry", "Crimson on white snow. Fresh droplets heading up the ledge.", 4.2f);
                break;
            }
        }
    }

    // Interactions (wraps -> twigs -> injured snow rabbit -> failed solo fire -> fallen spruce)
    if (input.just_pressed(Action::Interact) && !firecraft_.active) {
        if (!has_wraps_ && dist_xy(henry_pos_, wraps_pos_) < 32.0f) {
            has_wraps_ = true;
            rebuild_obstacles();
            cues.pickup = true;
            active_narrative().set_flag("act1_found_wraps", true);
            active_narrative().record_journal_entry(narrative::JournalEntry{
                "act1_wraps",
                narrative::StoryAct::ActI_WhiteExpanse,
                "Torn Tarp & Bark",
                "Snagged strips of frozen blue canvas and stripped birch bark from the drift. "
                "Tied them tight across my chest. Cuts the wind off my ribs.",
                false,
            });
            show_speech("Henry", "Torn tarp and bark wraps. Cuts the wind off my ribs.", 4.0f);
        } else if (!rabbit_harvested_ && dist_xy(henry_pos_, rabbit_pos_) < 36.0f) {
            rabbit_harvested_ = true;
            saw_blood_trail_ = true;
            cues.rabbit_rustle = true;
            survival_.hunger = std::min(100.0f, survival_.hunger + 42.0f);
            active_narrative().set_flag("act1_snow_rabbit", true);
            active_narrative().record_journal_entry(narrative::JournalEntry{
                "act1_crimson_rabbit",
                narrative::StoryAct::ActI_WhiteExpanse,
                "Crimson on the Drift",
                "Followed bright red drops up two icy shelves to a hurt snow rabbit curled "
                "against its burrow. The only color in the valley.",
                false,
            });
            show_speech("Henry", "I'm sorry. The cold leaves neither of us a choice.", 4.2f);
        } else {
            bool picked_twig = false;
            for (auto& tw : twigs_) {
                if (!tw.collected && dist_xy(henry_pos_, tw.pos) < 26.0f) {
                    tw.collected = true;
                    ++inventory_.deadfall_twigs;
                    // Count dry peelings from the bundle so firecraft can be attempted cleanly
                    if (inventory_.birch_bark == 0) {
                        inventory_.birch_bark = 1;
                    }
                    cues.pickup = true;
                    picked_twig = true;
                    show_speech("Henry", "Brittle spruce twigs. Worth trying at the stone ring.", 3.2f);
                    break;
                }
            }

            if (!picked_twig && !failed_fire_attempted_ && dist_xy(henry_pos_, firepit_pos_) < 34.0f) {
                if (begin_firecraft(firecraft_, inventory_)) {
                    show_speech("Henry", "Hold [R] to steady your hands, then [F] to strike.", 3.2f);
                } else {
                    show_speech("Henry", "Need dry twigs before trying the flint.", 3.0f);
                }
            } else if (!picked_twig && ready_for_shelter_end() &&
                       dist_xy(henry_pos_, shelter_pos_) < 38.0f) {
                shelter_montage_active_ = true;
                day_card_index_ = 1;
                day_card_timer_ = 0.0f;
                cues.scene_transition = true;
                show_speech("Henry", "Crawl beneath the spruce roots. Wait out the dark.", 3.0f);
            }
        }
    }

    // Punishing survival step (bare_state = 1.6x drain until wraps found; zero Dhurwin calm)
    const auto tile = grid_.sample_world(henry_pos_.xy());
    const bool exposed = physics::has_flag(tile.flags, physics::TileFlag::ExposedRidge);
    const bool sheltered = physics::has_flag(tile.flags, physics::TileFlag::Sheltered);
    wind_exposure_ = exposed ? 1.0f : (sheltered ? 0.25f : 0.65f);

    if (sheltered) {
        survival_.last_shelter_pos = shelter_spawn_pos_;
    }

    SurvivalContext sctx{};
    sctx.tile_flags = tile.flags;
    sctx.near_lit_fire = false;
    sctx.dhurwin_nearby = false;
    sctx.deep_breath_held = input.down(Action::DeepBreath);
    sctx.moving = henry_moving_;
    sctx.climbing = henry_climbing_;
    sctx.bare_state = bare_state();
    sctx.has_wraps = has_wraps_;

    const auto sres = step_survival(survival_, sctx, tuning_, dt_sec);
    henry_shivering_ = sres.shivering || bare_state();

    if (sres.collapsed) {
        henry_pos_ = sres.respawn_pos;
        henry_prev_ = henry_pos_;
        firecraft_.active = false;
        collapse_fade_ = 1.0f;
        cues.collapse_thud = true;
        show_speech("Henry", "Blacked out in the drift... dragged back under the spruce.", 4.2f);
    }

    update_context_prompt();
    return cues;
}

} // namespace dorian::gameplay
