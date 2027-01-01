#include "ventusample/crown_four_theme.h"

#include <math.h>
#include <stdint.h>

#define THEME_STEP_COUNT 32u
#define THEME_MAX_PEAK 0.28f

static const uint16_t kLeadHz[THEME_STEP_COUNT] = {
    330u, 392u, 494u, 392u, 330u, 294u, 392u, 440u,
    330u, 392u, 523u, 494u, 440u, 392u, 330u, 294u,
    330u, 392u, 494u, 587u, 523u, 494u, 392u, 330u,
    392u, 440u, 523u, 659u, 587u, 523u, 440u, 392u
};

static const uint16_t kBassHz[8u] = {
    82u, 82u, 73u, 73u, 65u, 65u, 73u, 73u
};

static size_t step_frame(size_t step)
{
    const uint64_t numerator = (uint64_t)step * VENTU_CROWN_FOUR_THEME_SAMPLE_RATE * 60u;
    return (size_t)(numerator / (VENTU_CROWN_FOUR_THEME_BPM * 4u));
}

static float square_wave(size_t frame, uint32_t frequency)
{
    const uint64_t phase = ((uint64_t)frame * frequency * UINT64_C(65536)
        / VENTU_CROWN_FOUR_THEME_SAMPLE_RATE) & UINT64_C(65535);
    return phase < UINT64_C(32768) ? 1.0f : -1.0f;
}

static float triangle_wave(size_t frame, uint32_t frequency)
{
    const uint64_t phase = ((uint64_t)frame * frequency * UINT64_C(65536)
        / VENTU_CROWN_FOUR_THEME_SAMPLE_RATE) & UINT64_C(65535);
    const float normalized = (float)phase / 32768.0f;
    return normalized < 1.0f ? normalized - 0.5f : 1.5f - normalized;
}

static float drum_pulse(size_t local_frame, int snare)
{
    const size_t duration = snare ? 1700u : 2600u;
    if (local_frame >= duration) return 0.0f;

    const float decay = 1.0f - (float)local_frame / (float)duration;
    if (snare) {
        const uint32_t hash = (uint32_t)local_frame * 1664525u + 1013904223u;
        const float noise = (float)((hash >> 16u) & 0xffu) / 127.5f - 1.0f;
        return noise * decay * 0.055f;
    }

    const float phase = (float)local_frame * 0.00092f;
    return sinf(phase) * decay * 0.095f;
}

size_t ventu_crown_four_theme_frame_count(uint32_t sample_rate_hz)
{
    if (sample_rate_hz != VENTU_CROWN_FOUR_THEME_SAMPLE_RATE) return 0u;
    return step_frame(THEME_STEP_COUNT);
}

int ventu_crown_four_theme_render(
    float *stereo_output,
    size_t output_frame_capacity,
    uint32_t sample_rate_hz,
    size_t *out_frame_count)
{
    if (out_frame_count == NULL) return 1;
    *out_frame_count = 0u;

    const size_t frame_count = ventu_crown_four_theme_frame_count(sample_rate_hz);
    if (stereo_output == NULL || frame_count == 0u ||
        output_frame_capacity > SIZE_MAX / (2u * sizeof(float))) return 1;
    if (output_frame_capacity < frame_count) return 2;

    for (size_t frame = 0u; frame < frame_count; ++frame) {
        const size_t step = (size_t)(((uint64_t)frame
            * VENTU_CROWN_FOUR_THEME_BPM * 4u)
            / ((uint64_t)VENTU_CROWN_FOUR_THEME_SAMPLE_RATE * 60u));
        const size_t safe_step = step < THEME_STEP_COUNT ? step : THEME_STEP_COUNT - 1u;
        const size_t start = step_frame(safe_step);
        const size_t local = frame - start;
        const size_t step_length = step_frame(safe_step + 1u) - start;

        const float lead_decay = 1.0f - 0.72f * ((float)local / (float)step_length);
        const float lead = square_wave(frame, kLeadHz[safe_step]) * 0.047f * lead_decay;
        const uint32_t bass_frequency = (safe_step % 4u == 0u)
            ? kBassHz[(safe_step / 4u) % 8u] : 0u;
        const float bass = bass_frequency == 0u ? 0.0f
            : triangle_wave(frame, bass_frequency) * 0.065f;

        float drums = 0.0f;
        if (safe_step % 16u == 0u) drums += drum_pulse(local, 0);
        if (safe_step % 16u == 8u) drums += drum_pulse(local, 1);
        if (safe_step % 4u == 2u) drums += square_wave(local, 880u) * 0.006f;

        const float mixed = lead + bass + drums;
        const float bounded = mixed > THEME_MAX_PEAK ? THEME_MAX_PEAK
            : mixed < -THEME_MAX_PEAK ? -THEME_MAX_PEAK : mixed;
        const float pan = (safe_step & 1u) == 0u ? 0.94f : 1.0f;
        stereo_output[frame * 2u] = bounded * pan;
        stereo_output[frame * 2u + 1u] = bounded;
    }

    *out_frame_count = frame_count;
    return 0;
}
