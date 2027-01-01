#ifndef VENTU_GAME_AUDIO_H
#define VENTU_GAME_AUDIO_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
#include <atomic>
typedef std::atomic<uint_least32_t> VentuAtomicUint32;
typedef std::atomic<uint_fast64_t> VentuAtomicUint64;
extern "C" {
#else
#include <stdatomic.h>
typedef atomic_uint_least32_t VentuAtomicUint32;
typedef atomic_uint_fast64_t VentuAtomicUint64;
#endif

#define VENTU_GAME_AUDIO_MAX_VOICES 64u
#define VENTU_GAME_AUDIO_MAX_BUSES 8u
#define VENTU_GAME_AUDIO_COMMAND_CAPACITY 256u
#define VENTU_GAME_AUDIO_MAX_FRAMES 2048u
#define VENTU_GAME_AUDIO_MIN_SAMPLE_RATE 8000u
#define VENTU_GAME_AUDIO_MAX_SAMPLE_RATE 192000u
#define VENTU_GAME_AUDIO_SCHEMA "ventusample.game-audio/v1"

typedef enum VentuGameAudioStatus {
    VENTU_GAME_AUDIO_OK = 0,
    VENTU_GAME_AUDIO_INVALID,
    VENTU_GAME_AUDIO_CAPACITY,
    VENTU_GAME_AUDIO_QUEUE_FULL,
    VENTU_GAME_AUDIO_UNSUPPORTED
} VentuGameAudioStatus;

typedef struct VentuGameAudioConfig {
    uint32_t sample_rate;
    uint32_t max_frames;
    uint32_t max_voices;
    uint32_t output_channels;
} VentuGameAudioConfig;

typedef struct VentuGameAudioClip {
    const float *samples;
    uint32_t frame_count;
    uint32_t sample_rate;
    uint32_t channels;
    uint32_t loop;
} VentuGameAudioClip;

typedef struct VentuGameAudioPlayParams {
    uint32_t voice_id;
    uint32_t bus_id;
    float gain;
    float pitch;
    float pan;
} VentuGameAudioPlayParams;

typedef struct VentuGameAudioProfile {
    uint32_t update_rate_hz;
    uint32_t bit_depth;
    float master_gain;
    float lowpass_hz;
    float saturation;
} VentuGameAudioProfile;

typedef struct VentuGameAudioStats {
    uint64_t rendered_frames;
    uint64_t voices_started;
    uint64_t commands_dropped;
    uint64_t invalid_commands;
    uint32_t commands_pending;
} VentuGameAudioStats;

typedef struct VentuGameAudioCommand {
    uint32_t type;
    uint32_t id;
    union {
        struct {
            VentuGameAudioClip clip;
            uint32_t bus_id;
            uint32_t pitch_q16;
            float gain;
            float pan_left;
            float pan_right;
        } play;
        struct { uint32_t fade_frames; } stop;
        struct {
            uint32_t pitch_q16;
            float gain;
            float pan_left;
            float pan_right;
        } voice;
        struct { float gain; uint32_t mute; uint32_t solo; } bus;
        struct {
            uint32_t update_rate_hz;
            uint32_t bit_depth;
            float master_gain;
            float lowpass_hz;
            float lowpass_coefficient;
            float saturation;
        } profile;
    } data;
} VentuGameAudioCommand;

typedef struct VentuGameAudioVoiceState {
    const float *samples;
    uint64_t phase_q32;
    uint64_t step_q32;
    uint32_t pitch_q16;
    uint32_t frame_count;
    uint32_t sample_rate;
    uint32_t channels;
    uint32_t bus_id;
    uint32_t loop;
    uint32_t active;
    uint32_t ramp_remaining;
    uint32_t stop_when_silent;
    float gain;
    float gain_target;
    float gain_step;
    float pan_left;
    float pan_right;
} VentuGameAudioVoiceState;

typedef struct VentuGameAudioBusState {
    float gain;
    float gain_target;
    float gain_step;
    uint32_t ramp_remaining;
    uint32_t mute;
    uint32_t solo;
} VentuGameAudioBusState;

typedef struct VentuGameAudioEngine {
    VentuGameAudioConfig config;
    VentuAtomicUint32 command_write;
    VentuAtomicUint32 command_read;
    VentuAtomicUint64 rendered_frames;
    VentuAtomicUint64 voices_started;
    VentuAtomicUint64 commands_dropped;
    VentuAtomicUint64 invalid_commands;
    VentuGameAudioCommand commands[VENTU_GAME_AUDIO_COMMAND_CAPACITY];
    VentuGameAudioVoiceState voices[VENTU_GAME_AUDIO_MAX_VOICES];
    VentuGameAudioBusState buses[VENTU_GAME_AUDIO_MAX_BUSES];
    uint32_t profile_update_rate_hz;
    uint32_t profile_bit_depth;
    uint32_t profile_phase;
    float profile_master_gain;
    float profile_lowpass_hz;
    float profile_lowpass_coefficient;
    float profile_saturation;
    float filter_left;
    float filter_right;
    float held_left;
    float held_right;
} VentuGameAudioEngine;

/* Caller-owned storage; initialization performs no heap allocation. */
VentuGameAudioStatus ventu_game_audio_init(VentuGameAudioEngine *engine, VentuGameAudioConfig config);

/* Single-producer control API; ventu_game_audio_render_f32 is the sole consumer. */
VentuGameAudioStatus ventu_game_audio_play(VentuGameAudioEngine *engine, VentuGameAudioClip clip,
                              VentuGameAudioPlayParams params);
VentuGameAudioStatus ventu_game_audio_stop(VentuGameAudioEngine *engine, uint32_t voice_id,
                              uint32_t fade_frames);
VentuGameAudioStatus ventu_game_audio_voice_set(VentuGameAudioEngine *engine, uint32_t voice_id,
                                   float gain, float pitch, float pan);
VentuGameAudioStatus ventu_game_audio_bus_set(VentuGameAudioEngine *engine, uint32_t bus_id,
                                 float gain, uint32_t mute, uint32_t solo);
VentuGameAudioStatus ventu_game_audio_profile_set(VentuGameAudioEngine *engine,
                                     VentuGameAudioProfile profile);

/* Real-time callback entry point: no allocation, blocking locks or I/O. */
VentuGameAudioStatus ventu_game_audio_render_f32(VentuGameAudioEngine *engine, float *output,
                                    size_t output_sample_capacity,
                                    uint32_t frames);
VentuGameAudioStatus ventu_game_audio_stats_snapshot(const VentuGameAudioEngine *engine,
                                        VentuGameAudioStats *out_stats);

#ifdef __cplusplus
}
#endif

#endif
