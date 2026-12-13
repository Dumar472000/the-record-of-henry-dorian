#include "dorian/gameplay/companion.hpp"

#include <algorithm>
#include <cmath>

namespace dorian::gameplay {

namespace {

float dist_xy(math::Vec3 a, math::Vec3 b) noexcept {
    return (a.xy() - b.xy()).length();
}

} // namespace

CompanionStepResult step_companion(CompanionState& state,
                                   math::Vec3 henry_pos,
                                   math::Vec3 fire_pos,
                                   bool has_tinder,
                                   bool fire_lit,
                                   bool call_just_pressed,
                                   float dt_sec) noexcept {
    CompanionStepResult res{};
    state.prev_pos = state.pos;
    if (dt_sec <= 0.0f) {
        return res;
    }

    // 1. Age fading pastel dust trail (vanishes cleanly after 3.0s — Foreshadowing Matrix)
    for (auto& m : state.dust_trail) {
        if (m.age_sec < CompanionState::kDustLifetimeSec) {
            m.age_sec += dt_sec;
        }
    }
    if (state.call_ripple > 0.0f) {
        state.call_ripple = std::max(0.0f, state.call_ripple - dt_sec * 0.85f);
    }

    // 2. Discover "The Hint" markers when Henry approaches within 34px
    for (auto& hint : state.hints) {
        if (!hint.discovered && dist_xy(henry_pos, hint.pos) <= 34.0f) {
            hint.discovered = true;
            ++state.hints_discovered;
            res.discovered_hint_id = static_cast<int>(hint.id);
            if (state.phase == DhurwinPhase::Hidden) {
                state.phase = DhurwinPhase::WaitingAtOverlook;
            }
            break;
        }
    }

    // 3. Meet Dhurwin at the pine overlook once he has emerged
    if (state.phase == DhurwinPhase::WaitingAtOverlook && dist_xy(henry_pos, state.pos) <= 56.0f) {
        state.phase = DhurwinPhase::GuidingToShelter;
        res.met_dhurwin = true;
    }

    // 4. Companion movement (never moves physical objects — glides gently and settles by fire)
    state.moving = false;
    state.pointing = false;

    if (state.phase == DhurwinPhase::GuidingToShelter || state.phase == DhurwinPhase::AtCampfire) {
        if (fire_lit) {
            state.phase = DhurwinPhase::AtCampfire;
        }

        math::Vec3 goal = state.pos;
        if (state.phase == DhurwinPhase::AtCampfire) {
            goal = {fire_pos.x + 34.0f, fire_pos.y - 4.0f, fire_pos.z};
        } else if (dist_xy(henry_pos, fire_pos) < 84.0f && has_tinder) {
            goal = {fire_pos.x + 30.0f, fire_pos.y - 2.0f, fire_pos.z};
            state.pointing = true;
        } else {
            // Follow Henry at a calm 38px trailing distance
            const math::Vec2 to_henry = henry_pos.xy() - state.pos.xy();
            const float d = to_henry.length();
            if (d > 42.0f) {
                goal = {henry_pos.x - (to_henry.x / d) * 34.0f,
                        henry_pos.y - (to_henry.y / d) * 34.0f,
                        henry_pos.z};
            }
        }

        const math::Vec2 delta = goal.xy() - state.pos.xy();
        const float dist = delta.length();
        if (dist > 2.5f) {
            const float speed = 42.0f;
            const float step = std::min(dist, speed * dt_sec);
            state.pos.x += (delta.x / dist) * step;
            state.pos.y += (delta.y / dist) * step;
            state.pos.z += (goal.z - state.pos.z) * std::min(1.0f, dt_sec * 6.0f);
            state.facing_left = delta.x < -0.5f;
            state.moving = true;

            state.dust_spawn_timer += dt_sec;
            if (state.dust_spawn_timer >= 0.14f) {
                state.dust_spawn_timer = 0.0f;
                state.dust_trail[state.next_dust_idx] = PastelDustMote{state.pos, 0.0f};
                state.next_dust_idx = (state.next_dust_idx + 1U) % CompanionState::kDustPoolSize;
            }
        } else {
            state.facing_left = henry_pos.x < state.pos.x;
        }
    }

    res.dhurwin_nearby = (state.phase != DhurwinPhase::Hidden) && (dist_xy(henry_pos, state.pos) <= 96.0f);

    // 5. Contextual "Call Dhurwin" companion mechanic
    if (call_just_pressed) {
        if (state.phase == DhurwinPhase::Hidden || state.phase == DhurwinPhase::WaitingAtOverlook) {
            res.call_response = CallDhurwinResponse::EchoOnly;
        } else {
            state.call_ripple = 1.0f;
            state.pointing = true;
            if (fire_lit) {
                res.call_response = CallDhurwinResponse::QuietCampfire;
            } else if (!has_tinder) {
                res.call_response = CallDhurwinResponse::PointsToTinder;
            } else if (dist_xy(henry_pos, fire_pos) > 52.0f) {
                res.call_response = CallDhurwinResponse::PointsToFirePit;
            } else {
                res.call_response = CallDhurwinResponse::SteadyYourHands;
            }
        }
    }

    return res;
}

} // namespace dorian::gameplay
