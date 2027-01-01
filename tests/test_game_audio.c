#include "ventusample/game_audio.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static void test_loop_mix_and_stats(void) {
    VentuGameAudioEngine engine;
    VentuGameAudioConfig config = {48000u, 256u, 8u, 2u};
    float samples[512], output[512];
    VentuGameAudioStats stats;
    VentuGameAudioClip clip;
    VentuGameAudioPlayParams params = {0u, 0u, 1.0f, 1.0f, 0.0f};
    size_t i;
    for (i = 0u; i < 512u; ++i) samples[i] = 0.25f;
    assert(ventu_game_audio_init(&engine, config) == VENTU_GAME_AUDIO_OK);
    clip = (VentuGameAudioClip){samples, 512u, 48000u, 1u, 1u};
    assert(ventu_game_audio_play(&engine, clip, params) == VENTU_GAME_AUDIO_OK);
    assert(ventu_game_audio_render_f32(&engine, output, 512u, 256u) == VENTU_GAME_AUDIO_OK);
    assert(fabsf(output[510] - 0.25f) < 0.002f);
    assert(fabsf(output[511] - 0.25f) < 0.002f);
    assert(ventu_game_audio_stats_snapshot(&engine, &stats) == VENTU_GAME_AUDIO_OK);
    assert(stats.rendered_frames == 256u && stats.voices_started == 1u);
    assert(stats.commands_pending == 0u);
}

static void test_bus_mute_and_voice_stop(void) {
    VentuGameAudioEngine engine;
    VentuGameAudioConfig config = {48000u, 128u, 4u, 2u};
    float samples[512], output[256];
    VentuGameAudioClip clip = {samples, 512u, 48000u, 1u, 1u};
    VentuGameAudioPlayParams params = {0u, 2u, 1.0f, 1.0f, 0.0f};
    size_t i;
    for (i = 0u; i < 512u; ++i) samples[i] = 0.5f;
    assert(ventu_game_audio_init(&engine, config) == VENTU_GAME_AUDIO_OK);
    assert(ventu_game_audio_play(&engine, clip, params) == VENTU_GAME_AUDIO_OK);
    assert(ventu_game_audio_render_f32(&engine, output, 256u, 128u) == VENTU_GAME_AUDIO_OK);
    assert(output[254] > 0.49f);
    assert(ventu_game_audio_bus_set(&engine, 2u, 1.0f, 1u, 0u) == VENTU_GAME_AUDIO_OK);
    assert(ventu_game_audio_render_f32(&engine, output, 256u, 128u) == VENTU_GAME_AUDIO_OK);
    assert(fabsf(output[254]) < 0.0001f);
    assert(ventu_game_audio_bus_set(&engine, 2u, 1.0f, 0u, 0u) == VENTU_GAME_AUDIO_OK);
    assert(ventu_game_audio_render_f32(&engine, output, 256u, 128u) == VENTU_GAME_AUDIO_OK);
    assert(output[254] > 0.49f);
    assert(ventu_game_audio_stop(&engine, 0u, 32u) == VENTU_GAME_AUDIO_OK);
    assert(ventu_game_audio_render_f32(&engine, output, 256u, 128u) == VENTU_GAME_AUDIO_OK);
    assert(fabsf(output[254]) < 0.0001f);
}

static void test_pan_and_profile_quantization(void) {
    VentuGameAudioEngine engine;
    VentuGameAudioConfig config = {48000u, 128u, 4u, 2u};
    VentuGameAudioProfile profile = {24000u, 8u, 1.0f, 10000.0f, 0.0f};
    float samples[256], output[256];
    VentuGameAudioClip clip = {samples, 256u, 48000u, 1u, 1u};
    VentuGameAudioPlayParams params = {0u, 0u, 1.0f, 1.0f, 1.0f};
    float quantized, scaled;
    size_t i;
    for (i = 0u; i < 256u; ++i) samples[i] = 0.5f;
    assert(ventu_game_audio_init(&engine, config) == VENTU_GAME_AUDIO_OK);
    assert(ventu_game_audio_profile_set(&engine, profile) == VENTU_GAME_AUDIO_OK);
    assert(ventu_game_audio_play(&engine, clip, params) == VENTU_GAME_AUDIO_OK);
    assert(ventu_game_audio_render_f32(&engine, output, 256u, 128u) == VENTU_GAME_AUDIO_OK);
    assert(fabsf(output[254]) < 0.0001f && output[255] > 0.35f);
    scaled = output[255] * 127.0f;
    quantized = roundf(scaled);
    assert(fabsf(scaled - quantized) < 0.015f);
}


static void test_low_rate_profile_preserves_music_duration(void) {
    VentuGameAudioEngine engine;
    VentuGameAudioConfig config = {48000u, 128u, 2u, 1u};
    VentuGameAudioProfile profile = {24000u, 16u, 1.0f, 0.0f, 0.0f};
    float samples[64];
    float output[128];
    VentuGameAudioClip clip = {samples, 64u, 48000u, 1u, 0u};
    VentuGameAudioPlayParams params = {0u, 0u, 1.0f, 1.0f, 0.0f};
    size_t i;

    for (i = 0u; i < 64u; ++i) samples[i] = 0.25f;
    assert(ventu_game_audio_init(&engine, config) == VENTU_GAME_AUDIO_OK);
    assert(ventu_game_audio_profile_set(&engine, profile) == VENTU_GAME_AUDIO_OK);
    assert(ventu_game_audio_play(&engine, clip, params) == VENTU_GAME_AUDIO_OK);
    assert(ventu_game_audio_render_f32(&engine, output, 128u, 128u) == VENTU_GAME_AUDIO_OK);
    assert(output[0] > 0.0f);
    assert(output[126] == 0.0f);
    assert(output[127] == 0.0f);
}

static void test_validation_and_queue_capacity(void) {
    VentuGameAudioEngine engine;
    VentuGameAudioConfig config = {48000u, 64u, 2u, 1u};
    VentuGameAudioStats stats;
    float output[64];
    uint32_t i;
    assert(ventu_game_audio_init(&engine, config) == VENTU_GAME_AUDIO_OK);
    assert(ventu_game_audio_bus_set(&engine, 0u, 1.0f, 0u, 0u) == VENTU_GAME_AUDIO_OK);
    for (i = 1u; i < VENTU_GAME_AUDIO_COMMAND_CAPACITY; ++i) {
        assert(ventu_game_audio_bus_set(&engine, i % VENTU_GAME_AUDIO_MAX_BUSES,
                                 1.0f, 0u, 0u) == VENTU_GAME_AUDIO_OK);
    }
    assert(ventu_game_audio_bus_set(&engine, 0u, 1.0f, 0u, 0u) == VENTU_GAME_AUDIO_QUEUE_FULL);
    assert(ventu_game_audio_stats_snapshot(&engine, &stats) == VENTU_GAME_AUDIO_OK);
    assert(stats.commands_pending == VENTU_GAME_AUDIO_COMMAND_CAPACITY);
    assert(stats.commands_dropped == 1u);
    assert(ventu_game_audio_render_f32(&engine, output, 63u, 64u) == VENTU_GAME_AUDIO_CAPACITY);
    assert(ventu_game_audio_render_f32(&engine, output, 64u, 64u) == VENTU_GAME_AUDIO_OK);
    assert(ventu_game_audio_play(&engine, (VentuGameAudioClip){NULL, 16u, 48000u, 1u, 0u},
        (VentuGameAudioPlayParams){0u, 0u, 1.0f, 1.0f, 0.0f}) == VENTU_GAME_AUDIO_INVALID);
    assert(ventu_game_audio_profile_set(&engine,
        (VentuGameAudioProfile){96000u, 24u, 1.0f, 0.0f, 0.0f}) == VENTU_GAME_AUDIO_INVALID);
    assert(ventu_game_audio_init(&engine,
        (VentuGameAudioConfig){48000u, 4096u, 2u, 2u}) == VENTU_GAME_AUDIO_INVALID);
}

int main(void) {
    test_loop_mix_and_stats();
    test_bus_mute_and_voice_stop();
    test_pan_and_profile_quantization();
    test_low_rate_profile_preserves_music_duration();
    test_validation_and_queue_capacity();
    puts("VentuSample game audio tests: PASS");
    return 0;
}
