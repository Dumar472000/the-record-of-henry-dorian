#include "dorian/audio/audio_engine.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#endif

#ifdef _MSC_VER
#pragma warning(push, 0)
#endif
#define MINIAUDIO_IMPLEMENTATION
#define MA_NO_DECODING
#define MA_NO_ENCODING
#include <miniaudio.h>
#ifdef _MSC_VER
#pragma warning(pop)
#endif

namespace dorian::audio {

namespace {

constexpr float kTwoPi = 6.28318530718f;

struct FastNoise {
    std::uint32_t state{0x9E3779B9U};

    float next_bipolar() noexcept {
        state ^= state << 13U;
        state ^= state >> 17U;
        state ^= state << 5U;
        return (static_cast<float>(state & 0x00FFFFFFU) / 8388608.0f) - 1.0f;
    }
};

struct ChimeVoice {
    bool active{false};
    float age{0.0f};
    float duration{2.2f};
    float freq{293.66f}; // D4
    float gain{0.18f};
    float phase{0.0f};
};

struct BurstVoice {
    bool active{false};
    float age{0.0f};
    float duration{0.1f};
    float lp_state{0.0f};
    float cutoff{0.15f};
    float gain{0.2f};
    float tone_freq{0.0f};
    float tone_phase{0.0f};
};

} // namespace

struct AudioEngine::Impl {
    ma_device device{};
    bool initialized{false};

    // Lock-free ambient parameters written by game thread, read by audio thread
    std::atomic<float> wind_exposure{0.35f};
    std::atomic<float> fire_proximity{0.0f};
    std::atomic<float> dread{20.0f};
    std::atomic<float> master_volume{0.65f};

    // Lock-free one-shot cue counters
    std::atomic<std::uint32_t> cue_step{0U};
    std::atomic<std::uint32_t> cue_deep_step{0U};
    std::atomic<std::uint32_t> cue_gravel_step{0U};
    std::atomic<std::uint32_t> cue_pickup{0U};
    std::atomic<std::uint32_t> cue_hint{0U};
    std::atomic<std::uint32_t> cue_dhurwin{0U};
    std::atomic<std::uint32_t> cue_spark{0U};
    std::atomic<std::uint32_t> cue_fail{0U};
    std::atomic<std::uint32_t> cue_ignite{0U};
    std::atomic<std::uint32_t> cue_raven{0U};
    std::atomic<std::uint32_t> cue_collapse{0U};
    std::atomic<std::uint32_t> cue_trunk{0U};
    std::atomic<std::uint32_t> cue_ambush_step{0U};
    std::atomic<std::uint32_t> cue_impact{0U};
    std::atomic<std::uint32_t> cue_rabbit{0U};
    std::atomic<std::uint32_t> cue_transition{0U};

    // Audio-thread-only DSP state (never touched on main thread after start)
    std::uint32_t seen_step{0U};
    std::uint32_t seen_deep_step{0U};
    std::uint32_t seen_gravel_step{0U};
    std::uint32_t seen_pickup{0U};
    std::uint32_t seen_hint{0U};
    std::uint32_t seen_dhurwin{0U};
    std::uint32_t seen_spark{0U};
    std::uint32_t seen_fail{0U};
    std::uint32_t seen_ignite{0U};
    std::uint32_t seen_raven{0U};
    std::uint32_t seen_collapse{0U};
    std::uint32_t seen_trunk{0U};
    std::uint32_t seen_ambush_step{0U};
    std::uint32_t seen_impact{0U};
    std::uint32_t seen_rabbit{0U};
    std::uint32_t seen_transition{0U};

    FastNoise rng{};
    float wind_lfo_phase{0.0f};
    float wind_bp1{0.0f};
    float wind_bp2{0.0f};
    float fire_lp{0.0f};
    float crackle_env{0.0f};
    float heart_timer{0.0f};
    float heart_phase{0.0f};

    std::array<ChimeVoice, 6> chimes{};
    std::array<BurstVoice, 6> bursts{};

    void spawn_chime(float freq, float duration, float gain) noexcept {
        for (auto& v : chimes) {
            if (!v.active) {
                v = ChimeVoice{true, 0.0f, duration, freq, gain, 0.0f};
                return;
            }
        }
        chimes[0] = ChimeVoice{true, 0.0f, duration, freq, gain, 0.0f};
    }

    void spawn_burst(float duration, float cutoff, float gain, float tone_freq = 0.0f) noexcept {
        for (auto& b : bursts) {
            if (!b.active) {
                b = BurstVoice{true, 0.0f, duration, 0.0f, cutoff, gain, tone_freq, 0.0f};
                return;
            }
        }
        bursts[0] = BurstVoice{true, 0.0f, duration, 0.0f, cutoff, gain, tone_freq, 0.0f};
    }

    void process_block(float* out_stereo, ma_uint32 frame_count, float sample_rate) noexcept {
        const float dt = 1.0f / std::max(sample_rate, 8000.0f);
        const float wind_exp = std::clamp(wind_exposure.load(std::memory_order_relaxed), 0.0f, 1.0f);
        const float fire_prox = std::clamp(fire_proximity.load(std::memory_order_relaxed), 0.0f, 1.0f);
        const float dread_val = std::clamp(dread.load(std::memory_order_relaxed), 0.0f, 100.0f);
        const float master = std::clamp(master_volume.load(std::memory_order_relaxed), 0.0f, 1.0f);

        auto poll = [](std::atomic<std::uint32_t>& counter, std::uint32_t& seen) noexcept -> bool {
            const std::uint32_t cur = counter.load(std::memory_order_relaxed);
            if (cur != seen) {
                seen = cur;
                return true;
            }
            return false;
        };

        if (poll(cue_step, seen_step)) {
            spawn_burst(0.085f, 0.14f, 0.16f);
        }
        if (poll(cue_deep_step, seen_deep_step)) {
            spawn_burst(0.135f, 0.08f, 0.22f);
        }
        if (poll(cue_gravel_step, seen_gravel_step)) {
            spawn_burst(0.065f, 0.36f, 0.15f);
        }
        if (poll(cue_pickup, seen_pickup)) {
            spawn_burst(0.11f, 0.28f, 0.14f, 520.0f);
        }
        if (poll(cue_spark, seen_spark)) {
            spawn_burst(0.09f, 0.45f, 0.20f, 2350.0f);
            spawn_chime(587.33f, 0.9f, 0.08f); // D5 subtle spark shimmer
        }
        if (poll(cue_fail, seen_fail)) {
            spawn_burst(0.07f, 0.18f, 0.12f, 290.0f);
        }
        if (poll(cue_ignite, seen_ignite)) {
            spawn_burst(0.55f, 0.09f, 0.34f);
            // Warm D-major-9 piano/cello chord bloom
            spawn_chime(146.83f, 3.2f, 0.15f); // D3 cello foundation
            spawn_chime(293.66f, 2.8f, 0.12f); // D4
            spawn_chime(369.99f, 2.6f, 0.10f); // F#4
            spawn_chime(440.00f, 2.6f, 0.09f); // A4
        }
        if (poll(cue_hint, seen_hint)) {
            spawn_chime(440.00f, 2.2f, 0.11f); // A4
            spawn_chime(659.25f, 2.0f, 0.08f); // E5
        }
        if (poll(cue_dhurwin, seen_dhurwin)) {
            spawn_chime(220.00f, 2.4f, 0.12f); // A3 warm cello
            spawn_chime(329.63f, 2.2f, 0.10f); // E4
            spawn_chime(369.99f, 2.0f, 0.08f); // F#4
        }
        if (poll(cue_raven, seen_raven)) {
            spawn_burst(0.28f, 0.22f, 0.22f, 540.0f);
        }
        if (poll(cue_collapse, seen_collapse)) {
            spawn_burst(0.45f, 0.04f, 0.36f, 64.0f);
        }
        if (poll(cue_trunk, seen_trunk)) {
            spawn_burst(0.16f, 0.26f, 0.20f, 340.0f);
        }
        if (poll(cue_ambush_step, seen_ambush_step)) {
            spawn_burst(0.095f, 0.30f, 0.28f, 115.0f);
        }
        if (poll(cue_impact, seen_impact)) {
            spawn_burst(0.50f, 0.035f, 0.42f, 52.0f);
        }
        if (poll(cue_rabbit, seen_rabbit)) {
            spawn_burst(0.18f, 0.16f, 0.13f);
        }
        if (poll(cue_transition, seen_transition)) {
            spawn_chime(146.83f, 2.4f, 0.10f);
            spawn_chime(220.00f, 2.2f, 0.08f);
        }

        for (ma_uint32 i = 0; i < frame_count; ++i) {
            const float white = rng.next_bipolar();

            // 1. Alpine Blizzard Wind (state-variable bandpass noise + gust LFO, clamped for SVF stability)
            wind_lfo_phase += dt * (0.14f + wind_exp * 0.22f);
            if (wind_lfo_phase >= 1.0f) wind_lfo_phase -= 1.0f;
            const float gust = 0.65f + 0.35f * std::sin(wind_lfo_phase * kTwoPi);
            const float f_wind = std::min(0.35f, (240.0f + wind_exp * 540.0f * gust) * kTwoPi * dt);
            const float q_wind = 0.28f;
            const float hp = white - wind_bp2 - q_wind * wind_bp1;
            wind_bp1 = std::clamp(wind_bp1 + f_wind * hp, -4.0f, 4.0f);
            wind_bp2 = std::clamp(wind_bp2 + f_wind * wind_bp1, -4.0f, 4.0f);
            const float wind_sample = wind_bp1 * (0.045f + wind_exp * 0.14f) * gust;

            // 2. Crackling Campfire (warm low rumble + stochastic pops)
            float fire_sample = 0.0f;
            if (fire_prox > 0.01f) {
                fire_lp += 0.018f * (white - fire_lp);
                if (rng.next_bipolar() > 0.9994f) {
                    crackle_env = 0.55f;
                }
                crackle_env *= 0.992f;
                fire_sample = (fire_lp * 0.32f + white * crackle_env * 0.28f) * fire_prox;
            }

            // 3. Muffled Dread Heartbeat when dread > 45
            float heart_sample = 0.0f;
            if (dread_val > 45.0f) {
                const float dread_t = (dread_val - 45.0f) / 55.0f;
                const float beat_period = 1.05f - dread_t * 0.42f;
                heart_timer += dt;
                if (heart_timer >= beat_period) {
                    heart_timer -= beat_period;
                }
                float env = 0.0f;
                if (heart_timer < 0.14f) {
                    env = std::sin((heart_timer / 0.14f) * 3.14159f);
                } else if (heart_timer > 0.24f && heart_timer < 0.36f) {
                    env = 0.65f * std::sin(((heart_timer - 0.24f) / 0.12f) * 3.14159f);
                }
                heart_phase += dt * 56.0f * kTwoPi;
                if (heart_phase > kTwoPi) heart_phase -= kTwoPi;
                heart_sample = std::sin(heart_phase) * env * dread_t * 0.26f;
            }

            // 4. Sparse Piano / Cello Harmonic Chimes
            float chime_sample = 0.0f;
            for (auto& v : chimes) {
                if (!v.active) continue;
                v.age += dt;
                if (v.age >= v.duration) {
                    v.active = false;
                    continue;
                }
                const float attack = std::min(1.0f, v.age / 0.06f);
                const float decay = std::exp(-v.age * (3.2f / v.duration));
                v.phase += dt * v.freq * kTwoPi;
                if (v.phase > kTwoPi) v.phase -= kTwoPi;
                const float body =
                    0.72f * std::sin(v.phase) + 0.22f * std::sin(v.phase * 2.0f) +
                    0.06f * std::sin(v.phase * 3.0f);
                chime_sample += body * attack * decay * v.gain;
            }

            // 5. Granular SFX Bursts (footsteps, flint, bark, raven)
            float burst_sample = 0.0f;
            for (auto& b : bursts) {
                if (!b.active) continue;
                b.age += dt;
                if (b.age >= b.duration) {
                    b.active = false;
                    continue;
                }
                const float env = 1.0f - (b.age / b.duration);
                b.lp_state += b.cutoff * (white - b.lp_state);
                float s = b.lp_state;
                if (b.tone_freq > 1.0f) {
                    const float pitch = b.tone_freq * (1.0f - 0.22f * (b.age / b.duration));
                    b.tone_phase += dt * pitch * kTwoPi;
                    if (b.tone_phase > kTwoPi) b.tone_phase -= kTwoPi;
                    s = s * 0.55f + std::sin(b.tone_phase) * 0.45f;
                }
                burst_sample += s * env * env * b.gain;
            }

            const float mono = (wind_sample + fire_sample + heart_sample + chime_sample + burst_sample) *
                               master;
            // Gentle soft-clipping prevents harsh digital distortion
            const float clipped = std::tanh(mono);
            out_stereo[i * 2U + 0U] = clipped;
            out_stereo[i * 2U + 1U] = clipped;
        }
    }

    static void data_callback(ma_device* device,
                              void* output,
                              const void* /*input*/,
                              ma_uint32 frame_count) {
        auto* self = static_cast<Impl*>(device->pUserData);
        auto* out = static_cast<float*>(output);
        if (self != nullptr && out != nullptr) {
            self->process_block(out, frame_count, static_cast<float>(device->sampleRate));
        }
    }
};

AudioEngine::AudioEngine() : impl_(std::make_unique<Impl>()) {}

AudioEngine::~AudioEngine() {
    shutdown();
}

bool AudioEngine::init(std::string& out_error) {
    if (active_) {
        return true;
    }

    ma_device_config cfg = ma_device_config_init(ma_device_type_playback);
    cfg.playback.format = ma_format_f32;
    cfg.playback.channels = 2;
    cfg.sampleRate = 48000;
    cfg.dataCallback = &AudioEngine::Impl::data_callback;
    cfg.pUserData = impl_.get();

    const ma_result res = ma_device_init(nullptr, &cfg, &impl_->device);
    if (res != MA_SUCCESS) {
        out_error = "miniaudio ma_device_init failed (code " + std::to_string(res) + ")";
        return false;
    }

    impl_->initialized = true;
    const ma_result start_res = ma_device_start(&impl_->device);
    if (start_res != MA_SUCCESS) {
        ma_device_uninit(&impl_->device);
        impl_->initialized = false;
        out_error = "miniaudio ma_device_start failed (code " + std::to_string(start_res) + ")";
        return false;
    }

    active_ = true;
    return true;
}

void AudioEngine::shutdown() noexcept {
    if (impl_ && impl_->initialized) {
        ma_device_uninit(&impl_->device);
        impl_->initialized = false;
    }
    active_ = false;
}

void AudioEngine::set_ambient(const AmbientAudioParams& params) noexcept {
    if (!impl_) return;
    impl_->wind_exposure.store(params.wind_exposure, std::memory_order_relaxed);
    impl_->fire_proximity.store(params.fire_proximity, std::memory_order_relaxed);
    impl_->dread.store(params.dread_0_to_100, std::memory_order_relaxed);
    impl_->master_volume.store(params.master_volume, std::memory_order_relaxed);
}

void AudioEngine::trigger_cues(const gameplay::GameplayAudioCues& cues) noexcept {
    if (!impl_) return;
    if (cues.footstep) {
        if (cues.deep_snow_step) {
            impl_->cue_deep_step.fetch_add(1U, std::memory_order_relaxed);
        } else {
            impl_->cue_step.fetch_add(1U, std::memory_order_relaxed);
        }
    }
    if (cues.gravel_step) impl_->cue_gravel_step.fetch_add(1U, std::memory_order_relaxed);
    if (cues.pickup) impl_->cue_pickup.fetch_add(1U, std::memory_order_relaxed);
    if (cues.hint_chime) impl_->cue_hint.fetch_add(1U, std::memory_order_relaxed);
    if (cues.dhurwin_chime) impl_->cue_dhurwin.fetch_add(1U, std::memory_order_relaxed);
    if (cues.flint_spark) impl_->cue_spark.fetch_add(1U, std::memory_order_relaxed);
    if (cues.flint_fail) impl_->cue_fail.fetch_add(1U, std::memory_order_relaxed);
    if (cues.fire_ignited) impl_->cue_ignite.fetch_add(1U, std::memory_order_relaxed);
    if (cues.raven_caw) impl_->cue_raven.fetch_add(1U, std::memory_order_relaxed);
    if (cues.collapse_thud) impl_->cue_collapse.fetch_add(1U, std::memory_order_relaxed);
    if (cues.trunk_rummage) impl_->cue_trunk.fetch_add(1U, std::memory_order_relaxed);
    if (cues.approaching_footsteps) impl_->cue_ambush_step.fetch_add(1U, std::memory_order_relaxed);
    if (cues.impact_blackout) impl_->cue_impact.fetch_add(1U, std::memory_order_relaxed);
    if (cues.rabbit_rustle) impl_->cue_rabbit.fetch_add(1U, std::memory_order_relaxed);
    if (cues.scene_transition) impl_->cue_transition.fetch_add(1U, std::memory_order_relaxed);
}

} // namespace dorian::audio
