#include "dorian/gameplay/day5_slice.hpp"

#include <algorithm>
#include <cmath>

namespace dorian::gameplay {

namespace {

float dist_xy(math::Vec3 a, math::Vec3 b) noexcept {
    return (a.xy() - b.xy()).length();
}

} // namespace

Day5Slice::Day5Slice() {
    reset();
}

bool Day5Slice::is_playable_tile(int tx, int ty) const noexcept {
    // Tier 3: Exposed Ridge Lookout (NE bluff overlooking Monet peaks)
    if (ty >= 8 && ty <= 13 && tx >= 30 && tx <= 49) {
        return true;
    }
    // Tier 2: Fifth-Day Campfire Shelf & Eastern Overlook
    if (ty >= 13 && ty <= 22 && tx >= 20 && tx <= 47 - (ty - 13) / 3) {
        return true;
    }
    // Tier 1: Pine Switchback Terrace & Fallen Log Bridge
    if (ty >= 19 && ty <= 26 && tx >= 6 && tx <= 34) {
        // Narrow icy gully at tx 21..22 except across the fallen-log bridge (ty 21..23)
        if ((tx == 21 || tx == 22) && ty >= 23 && ty <= 25) {
            return false;
        }
        return true;
    }
    // Tier 0: Lower Frozen Pine Hollow (Starting Windbreak Shelter)
    if (ty >= 26 && ty <= 35 && tx >= 4 && tx <= 27 - (ty - 26) / 2) {
        return true;
    }
    return false;
}

bool Day5Slice::is_stairs_tile(int tx, int ty) const noexcept {
    // Tier 0 -> Tier 1 carved stone stairs
    if ((tx == 15 || tx == 16) && (ty == 25 || ty == 26)) {
        return true;
    }
    // Tier 1 -> Tier 2 carved stone stairs
    if ((tx == 26 || tx == 27) && (ty == 19 || ty == 20)) {
        return true;
    }
    // Tier 2 -> Tier 3 ridge lookout stairs
    if ((tx == 36 || tx == 37) && (ty == 12 || ty == 13)) {
        return true;
    }
    return false;
}

bool Day5Slice::is_bridge_tile(int tx, int ty) const noexcept {
    return (tx >= 20 && tx <= 23) && (ty == 21 || ty == 22);
}

void Day5Slice::build_basin_terrain() noexcept {
    using physics::TileFlag;
    for (int ty = 0; ty < kGridRows; ++ty) {
        for (int tx = 0; tx < kGridCols; ++tx) {
            if (!is_playable_tile(tx, ty)) {
                grid_.set_tile(tx, ty, 0U, static_cast<std::uint8_t>(TileFlag::Blocked));
                continue;
            }
            if (ty <= 12) {
                grid_.set_tile(
                    tx,
                    ty,
                    3U,
                    static_cast<std::uint8_t>(TileFlag::ExposedRidge | TileFlag::VantageLookout));
            } else if (ty <= 19 && tx >= 20) {
                const bool hearth_alcove = (tx >= 26 && tx <= 33 && ty >= 15 && ty <= 19);
                const std::uint8_t flags =
                    hearth_alcove ? static_cast<std::uint8_t>(TileFlag::Sheltered)
                                  : static_cast<std::uint8_t>(TileFlag::VantageLookout);
                grid_.set_tile(tx, ty, 2U, flags);
            } else if (ty <= 25) {
                const bool drift = (tx <= 10 || tx >= 31);
                grid_.set_tile(
                    tx, ty, 1U, drift ? static_cast<std::uint8_t>(TileFlag::DeepSnow) : 0U);
            } else {
                const bool windbreak = (tx >= 8 && tx <= 12 && ty >= 28 && ty <= 31);
                const std::uint8_t flags =
                    windbreak ? static_cast<std::uint8_t>(TileFlag::Sheltered)
                              : static_cast<std::uint8_t>(TileFlag::DeepSnow);
                grid_.set_tile(tx, ty, 0U, flags);
            }
        }
    }
}

void Day5Slice::reset() {
    build_basin_terrain();

    tuning_ = SurvivalTuning{};
    survival_ = SurvivalState{};
    survival_.warmth = 68.0f;
    survival_.stamina = 100.0f;
    survival_.hunger = 64.0f;
    survival_.dread = 32.0f;

    shelter_pos_ = {152.0f, 468.0f, 0.0f};
    shelter_spawn_pos_ = {172.0f, 490.0f, 0.0f};
    fire_pos_ = {472.0f, 286.0f, 24.0f};
    raven_pos_ = {216.0f, 386.0f, 12.0f};
    raven_cawed_ = false;

    survival_.last_shelter_pos = shelter_spawn_pos_;
    henry_pos_ = shelter_spawn_pos_;
    henry_prev_ = henry_pos_;
    henry_facing_left_ = false;
    henry_moving_ = false;
    henry_climbing_ = false;
    henry_shivering_ = false;
    henry_anim_t_ = 0.0f;
    step_timer_ = 0.0f;

    inventory_ = ForageInventory{};
    firecraft_ = FirecraftState{};

    pickups_ = {{
        {PickupKind::BirchBark, {206.0f, 468.0f, 0.0f}, false},
        {PickupKind::DeadfallTwigs, {254.0f, 446.0f, 0.0f}, false},
        {PickupKind::BirchBark, {178.0f, 366.0f, 12.0f}, false},
        {PickupKind::DeadfallTwigs, {368.0f, 354.0f, 12.0f}, false},
        {PickupKind::BirchBark, {406.0f, 304.0f, 24.0f}, false},
        {PickupKind::DeadfallTwigs, {524.0f, 302.0f, 24.0f}, false},
    }};

    companion_ = CompanionState{};
    companion_.phase = DhurwinPhase::Hidden;
    companion_.pos = {566.0f, 258.0f, 24.0f};
    companion_.prev_pos = companion_.pos;
    companion_.hints = {{
        {0U, {290.0f, 368.0f, 12.0f}, false, false}, // Chalked pine stump
        {1U, {532.0f, 272.0f, 24.0f}, false, true},  // Balanced shepherd cairn
        {2U, {638.0f, 178.0f, 36.0f}, false, true},  // High ridge lookout cairn
    }};

    if (external_narrative_ == nullptr) {
        narrative_ = narrative::NarrativeState{};
    }
    active_narrative().set_act(narrative::StoryAct::ActII_TheHint);
    active_narrative().record_journal_entry(narrative::JournalEntry{
        "day5_morning",
        narrative::StoryAct::ActII_TheHint,
        "Day Five - Pine Basin",
        "Four days without a spark. My knuckles split on the flint. "
        "Something hummed behind the spruce when I stood up.",
        false,
    });

    journal_open_ = false;
    active_speaker_.clear();
    active_line_.clear();
    speech_timer_ = 0.0f;
    context_prompt_.clear();
    wind_exposure_ = 0.35f;
    elapsed_sec_ = 0.0f;
    collapse_fade_ = 0.0f;

    pines_ = {{
        {{102.0f, 452.0f, 0.0f}, true},   {{290.0f, 520.0f, 0.0f}, false},
        {{124.0f, 540.0f, 0.0f}, true},   {{374.0f, 456.0f, 0.0f}, true},
        {{136.0f, 344.0f, 12.0f}, true},  {{244.0f, 336.0f, 12.0f}, false},
        {{402.0f, 386.0f, 12.0f}, true},  {{506.0f, 366.0f, 12.0f}, false},
        {{356.0f, 258.0f, 24.0f}, true},  {{444.0f, 246.0f, 24.0f}, true},
        {{504.0f, 244.0f, 24.0f}, false}, {{654.0f, 254.0f, 24.0f}, true},
        {{696.0f, 294.0f, 24.0f}, false}, {{518.0f, 166.0f, 36.0f}, true},
        {{602.0f, 152.0f, 36.0f}, false}, {{724.0f, 166.0f, 36.0f}, true},
        {{372.0f, 316.0f, 24.0f}, false}, {{196.0f, 514.0f, 0.0f}, false},
    }};
    boulders_ = {{
        {244.0f, 488.0f, 0.0f},  {312.0f, 396.0f, 12.0f}, {354.0f, 292.0f, 24.0f},
        {598.0f, 286.0f, 24.0f}, {552.0f, 182.0f, 36.0f}, {676.0f, 188.0f, 36.0f},
    }};
    sedge_tufts_ = {{
        {214.0f, 492.0f, 0.0f},  {288.0f, 466.0f, 0.0f},  {264.0f, 384.0f, 12.0f},
        {454.0f, 314.0f, 24.0f}, {518.0f, 294.0f, 24.0f}, {612.0f, 192.0f, 36.0f},
    }};
    rebuild_obstacles();

    show_speech("Henry", "Cold enough to crack teeth. Dry bark first, then higher ground.", 5.0f);
    update_context_prompt();
}

void Day5Slice::rebuild_obstacles() noexcept {
    obstacle_count_ = 0U;
    auto push_obs = [&](math::Vec2 center, math::Vec2 half, std::uint8_t tier) noexcept {
        if (obstacle_count_ < kMaxObstacles) {
            obstacles_[obstacle_count_++] = physics::SolidObstacle{center, half, tier, tier};
        }
    };

    // Fallen spruce windbreak, stone firepit, and perched raven
    push_obs({shelter_pos_.x, shelter_pos_.y - 6.0f}, {20.0f, 8.0f}, 0U);
    push_obs({fire_pos_.x, fire_pos_.y - 3.0f}, {12.0f, 7.0f}, 2U);
    push_obs({raven_pos_.x, raven_pos_.y - 2.0f}, {8.0f, 4.0f}, 1U);

    // Hint landmarks (chalked pine stump & stacked shepherd cairns)
    for (const auto& h : companion_.hints) {
        const auto tier = static_cast<std::uint8_t>(std::round(h.pos.z / kTierHeightPx));
        push_obs({h.pos.x, h.pos.y - 4.0f}, {9.0f, 5.0f}, tier);
    }

    // All 18 alpine pine trunks
    for (const auto& t : pines_) {
        const auto tier = static_cast<std::uint8_t>(std::round(t.pos.z / kTierHeightPx));
        if (t.tall) {
            push_obs({t.pos.x, t.pos.y - 5.0f}, {10.0f, 6.0f}, tier);
        } else {
            push_obs({t.pos.x, t.pos.y - 4.0f}, {8.0f, 5.0f}, tier);
        }
    }

    // All 6 snow-capped alpine boulders
    for (const auto& b : boulders_) {
        const auto tier = static_cast<std::uint8_t>(std::round(b.z / kTierHeightPx));
        push_obs({b.x, b.y - 4.0f}, {9.0f, 5.0f}, tier);
    }
}

void Day5Slice::show_speech(std::string_view speaker,
                            std::string_view line,
                            float duration_sec) noexcept {
    active_speaker_ = speaker;
    active_line_ = line;
    speech_timer_ = duration_sec;
}

void Day5Slice::update_context_prompt() noexcept {
    context_prompt_.clear();
    if (journal_open_) {
        context_prompt_ = "[Tab] Close Record";
        return;
    }
    if (firecraft_.active) {
        context_prompt_ = "[Hold R] Steady Breath   [F] Strike Flint on Peak";
        return;
    }

    for (const auto& p : pickups_) {
        if (!p.collected && dist_xy(henry_pos_, p.pos) <= 28.0f) {
            context_prompt_ = (p.kind == PickupKind::BirchBark) ? "[F] Gather Birch Bark"
                                                                : "[F] Gather Dry Twigs";
            return;
        }
    }

    if (!firecraft_.lit && dist_xy(henry_pos_, fire_pos_) <= 44.0f) {
        if (inventory_.has_tinder()) {
            context_prompt_ = "[F] Strike Flint   [E] Call Dhurwin";
        } else {
            context_prompt_ = "Need Birch Bark & Dry Twigs to kindle";
        }
        return;
    }

    if (companion_.phase != DhurwinPhase::Hidden &&
        companion_.phase != DhurwinPhase::WaitingAtOverlook) {
        context_prompt_ = "[E] Call Dhurwin   [Hold R] Deep Breath   [Tab] Record";
    } else {
        context_prompt_ = "[Space] Climb Ledge   [Hold R] Deep Breath   [Tab] Record";
    }
}

Day5AudioCues Day5Slice::fixed_update(const input::InputState& input, float dt_sec) {
    Day5AudioCues cues{};
    elapsed_sec_ += dt_sec;
    henry_prev_ = henry_pos_;

    if (collapse_fade_ > 0.0f) {
        collapse_fade_ = std::max(0.0f, collapse_fade_ - dt_sec * 0.7f);
    }
    if (speech_timer_ > 0.0f) {
        speech_timer_ = std::max(0.0f, speech_timer_ - dt_sec);
        if (speech_timer_ <= 0.0f) {
            active_speaker_.clear();
            active_line_.clear();
        }
    }

    if (input.just_pressed(input::Action::Journal)) {
        journal_open_ = !journal_open_;
        update_context_prompt();
        return cues;
    }
    if (journal_open_) {
        return cues;
    }

    const bool interact_pressed = input.just_pressed(input::Action::Interact);
    const bool call_pressed = input.just_pressed(input::Action::CallDhurwin);
    const bool breath_held = input.down(input::Action::DeepBreath);

    // 1. Movement & Oblique Ledge Climbing (paused while kneeling at firecraft)
    henry_moving_ = false;
    henry_climbing_ = false;
    const auto cell_before = grid_.sample_world(henry_pos_.xy());
    std::uint8_t resting_flags = cell_before.flags;

    if (!firecraft_.active) {
        const math::Vec2 axis = input.move_axis();
        henry_moving_ = axis.length_sq() > 0.01f;
        if (axis.x < -0.1f) henry_facing_left_ = true;
        if (axis.x > 0.1f) henry_facing_left_ = false;

        const bool in_deep_snow =
            physics::has_flag(cell_before.flags, physics::TileFlag::DeepSnow);
        float speed = in_deep_snow ? 46.0f : 62.0f;
        if (survival_.frost_tremor_sec > 0.0f) {
            speed *= 0.82f;
        }

        physics::ObliqueMoveRequest req{};
        req.position = henry_pos_;
        req.half_extents = {5.0f, 4.0f};
        req.delta_xy = axis * (speed * dt_sec);
        req.climb_requested = input.down(input::Action::Climb);
        req.has_stamina = survival_.stamina > 4.0f;
        req.obstacles = active_obstacles();

        const auto res = physics::move_with_elevation(grid_, req);
        henry_pos_ = res.position;
        henry_climbing_ = res.climbed;
        resting_flags = res.resting_flags;

        if (henry_moving_) {
            henry_anim_t_ += dt_sec * (in_deep_snow ? 4.8f : 6.0f);
            step_timer_ += dt_sec;
            const float cadence = in_deep_snow ? 0.36f : 0.27f;
            if (step_timer_ >= cadence) {
                step_timer_ = 0.0f;
                cues.footstep = true;
                cues.deep_snow_step = in_deep_snow;
            }
        } else {
            henry_anim_t_ = 0.0f;
        }
    }

    // 2. Ambient Raven Ambush Cue
    if (!raven_cawed_ && dist_xy(henry_pos_, raven_pos_) <= 58.0f) {
        raven_cawed_ = true;
        cues.raven_caw = true;
        survival_.dread = std::min(100.0f, survival_.dread + 6.0f);
        show_speech("Henry", "Still watching me from the pines.", 3.5f);
    }

    // 3. Forage Pickups (Birch Bark & Dry Twigs)
    if (interact_pressed && !firecraft_.active) {
        for (auto& p : pickups_) {
            if (!p.collected && dist_xy(henry_pos_, p.pos) <= 28.0f) {
                p.collected = true;
                cues.pickup = true;
                if (p.kind == PickupKind::BirchBark) {
                    ++inventory_.birch_bark;
                    show_speech("Henry", "Dry curls of birch bark. Paper-thin.", 3.0f);
                } else {
                    ++inventory_.deadfall_twigs;
                    show_speech("Henry", "Snapped spruce twigs. Dry inside.", 3.0f);
                }
                break;
            }
        }
    }

    // 4. Hints & Dhurwin Companion System
    const auto comp_res = step_companion(companion_,
                                         henry_pos_,
                                         fire_pos_,
                                         inventory_.has_tinder(),
                                         firecraft_.lit,
                                         call_pressed,
                                         dt_sec);

    if (comp_res.discovered_hint_id >= 0) {
        cues.hint_chime = true;
        if (comp_res.discovered_hint_id == 0) {
            active_narrative().set_flag("day5_hint_stump", true);
            active_narrative().record_journal_entry(narrative::JournalEntry{
                "day5_the_hint",
                narrative::StoryAct::ActII_TheHint,
                "The Hint",
                "Yellow chalk on pine bark, dry beneath fresh snow. "
                "Then balanced cairn stones above the steps. Someone walked ahead of me.",
                false,
            });
            show_speech("Henry", "Chalk on wet bark. Pointing up the steps.", 4.5f);
        } else if (comp_res.discovered_hint_id == 1) {
            active_narrative().set_flag("day5_hint_cairn", true);
            show_speech("Henry", "Four stones stacked in a gale. Fresh snow around them.", 4.0f);
        } else {
            active_narrative().set_flag("day5_ridge_lookout", true);
            show_speech("Henry", "The whole valley drops away into mist from up here.", 4.5f);
        }
    }

    if (comp_res.met_dhurwin) {
        cues.dhurwin_chime = true;
        active_narrative().set_flag("met_dhurwin", true);
        show_speech("Dhurwin",
                    "Easy, friend. Step out of the wind before your fingers lock.",
                    5.0f);
    }

    if (comp_res.call_response != CallDhurwinResponse::None) {
        if (comp_res.call_response == CallDhurwinResponse::EchoOnly) {
            show_speech("Henry", "Hello? ...Just wind off the spruce.", 3.0f);
        } else {
            cues.dhurwin_chime = true;
            switch (comp_res.call_response) {
                case CallDhurwinResponse::PointsToTinder:
                    show_speech("Dhurwin",
                                "Peel dry birch bark from the lower hollow. Wet wood won't take.",
                                4.5f);
                    break;
                case CallDhurwinResponse::PointsToFirePit:
                    show_speech("Dhurwin",
                                "There's a stone ring sheltered by the pines. Build it there.",
                                4.5f);
                    break;
                case CallDhurwinResponse::SteadyYourHands:
                    show_speech("Dhurwin",
                                "You're blowing the spark out, Henry. Hold your breath steady.",
                                5.0f);
                    break;
                case CallDhurwinResponse::QuietCampfire:
                    show_speech("Dhurwin",
                                "Warmth holds longer when you stop fighting the cold.",
                                4.5f);
                    break;
                default:
                    break;
            }
        }
    }

    // 5. Breath-and-Spark Firecraft
    const bool at_fire_pit = dist_xy(henry_pos_, fire_pos_) <= 44.0f;
    if (!firecraft_.active && !firecraft_.lit && at_fire_pit && interact_pressed && !cues.pickup) {
        if (begin_firecraft(firecraft_, inventory_)) {
            if (comp_res.dhurwin_nearby) {
                show_speech("Dhurwin",
                            "Hold your breath calm, then strike on the warm pulse.",
                            4.5f);
            } else {
                show_speech("Henry", "Come on... catch. Hold still.", 3.0f);
            }
        } else {
            show_speech("Henry", "Nothing dry to burn yet. Need bark and twigs.", 3.2f);
        }
    } else if (firecraft_.active) {
        // Allow Henry to stand up and step away at any time without losing tinder
        if (input.move_axis().length_sq() > 0.01f) {
            cancel_firecraft();
            show_speech("Henry", "Not yet. Need a steadier spot.", 2.2f);
        } else {
            FirecraftInput fin{};
            fin.deep_breath_held = breath_held;
            fin.dhurwin_guiding = comp_res.dhurwin_nearby;
            fin.strike_just_pressed = interact_pressed;
            fin.warmth = survival_.warmth;
            fin.dread = survival_.dread;

            const auto fres = step_firecraft(firecraft_, inventory_, fin, dt_sec);
            if (fres.failed_trembling) {
                cues.flint_fail = true;
                active_narrative().set_flag("day5_failed_solo_fire", true);
                show_speech("Henry", "My fingers won't bend around the flint.", 4.0f);
            } else if (fres.spark_hit) {
                cues.flint_spark = true;
                show_speech("Dhurwin", "Good. Keep your palms cupped like a moth.", 2.5f);
            } else if (fres.spark_missed) {
                cues.flint_fail = true;
            } else if (fres.ignited) {
                cues.fire_ignited = true;
                survival_.last_shelter_pos = {fire_pos_.x - 24.0f, fire_pos_.y + 8.0f, fire_pos_.z};
                active_narrative().set_flag("day5_first_fire_lit", true);
                active_narrative().record_journal_entry(narrative::JournalEntry{
                    "day5_first_fire",
                    narrative::StoryAct::ActII_TheHint,
                    "Dhurwin Mulyall",
                    "Fire caught on the third strike. He showed me how to hold my breath steady, "
                    "though he never once touched the stone. Odd - his tracks fade in fresh snow "
                    "before I can look back.",
                    true,
                });
                show_speech("Dhurwin", "There. Hold your hands near the cedar, Henry.", 5.5f);
            }
        }
    }

    // 6. True Frost Survival Step
    const bool near_lit_fire = firecraft_.lit && dist_xy(henry_pos_, fire_pos_) <= 72.0f;
    SurvivalContext sctx{};
    sctx.tile_flags = resting_flags;
    sctx.near_lit_fire = near_lit_fire;
    sctx.dhurwin_nearby = comp_res.dhurwin_nearby;
    sctx.deep_breath_held = breath_held;
    sctx.moving = henry_moving_;
    sctx.climbing = henry_climbing_;

    const auto sres = step_survival(survival_, sctx, tuning_, dt_sec);
    henry_shivering_ = sres.shivering;
    if (sres.collapsed) {
        cues.collapse_thud = true;
        cancel_firecraft();
        inventory_.drop_loose_tinder();
        // Guarantee zero soft-locks: replenish lower-hollow bark & twigs if fire is still unlit
        if (!firecraft_.lit) {
            pickups_[0].collected = false;
            pickups_[1].collected = false;
        }
        henry_pos_ = sres.respawn_pos;
        henry_prev_ = henry_pos_;
        collapse_fade_ = 1.0f;
        show_speech("Henry", "Woke up curled in the spruce... lost my dry twigs.", 5.0f);
    }

    // Smooth wind exposure factor for procedural wind DSP
    float target_wind = 0.42f;
    if (physics::has_flag(resting_flags, physics::TileFlag::ExposedRidge)) {
        target_wind = 1.0f;
    } else if (physics::has_flag(resting_flags, physics::TileFlag::Sheltered) || near_lit_fire) {
        target_wind = 0.18f;
    }
    wind_exposure_ += (target_wind - wind_exposure_) * std::min(1.0f, dt_sec * 3.0f);

    update_context_prompt();
    return cues;
}

} // namespace dorian::gameplay
