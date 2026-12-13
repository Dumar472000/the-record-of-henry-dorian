#pragma once

namespace dorian::gameplay {

/// Shared procedural audio trigger flags emitted by headless scene fixed_update() calls.
struct GameplayAudioCues {
    bool footstep{false};
    bool deep_snow_step{false};
    bool gravel_step{false};
    bool pickup{false};
    bool hint_chime{false};
    bool dhurwin_chime{false};
    bool flint_spark{false};
    bool flint_fail{false};
    bool fire_ignited{false};
    bool collapse_thud{false};
    bool raven_caw{false};
    bool trunk_rummage{false};
    bool approaching_footsteps{false};
    bool impact_blackout{false};
    bool rabbit_rustle{false};
    bool scene_transition{false};
};

using Day5AudioCues = GameplayAudioCues;

} // namespace dorian::gameplay
