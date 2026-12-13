#pragma once

#include "dorian/gameplay/audio_cues.hpp"

#include <atomic>
#include <cstdint>
#include <memory>
#include <string>

namespace dorian::audio {

struct AmbientAudioParams {
    float wind_exposure{0.35f};  // 0..1 (sheltered -> exposed ridge)
    float fire_proximity{0.0f};  // 0..1 (0 = unlit/far, 1 = right beside lit fire)
    float dread_0_to_100{20.0f}; // Heartbeat emerges > 45
    float master_volume{0.65f};
};

/// Real-time procedural DSP soundscape on miniaudio (zero audio-thread allocations).
class AudioEngine {
public:
    AudioEngine();
    ~AudioEngine();

    AudioEngine(const AudioEngine&) = delete;
    AudioEngine& operator=(const AudioEngine&) = delete;

    bool init(std::string& out_error);
    void shutdown() noexcept;

    void set_ambient(const AmbientAudioParams& params) noexcept;
    void trigger_cues(const gameplay::GameplayAudioCues& cues) noexcept;

    [[nodiscard]] bool active() const noexcept { return active_; }

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
    bool active_{false};
};

} // namespace dorian::audio
