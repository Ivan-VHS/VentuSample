#include "dsp.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void require(int condition, const char *message) {
    if (!condition) {
        fprintf(stderr, "FAILED: %s\n", message);
        exit(EXIT_FAILURE);
    }
}

static double tone_amplitude(const float *samples, size_t frames,
                             unsigned channels, unsigned channel,
                             unsigned sample_rate, double frequency_hz) {
    double real = 0.0;
    double imaginary = 0.0;
    size_t frame;
    for (frame = 0u; frame < frames; ++frame) {
        const double phase = 2.0 * 3.14159265358979323846 * frequency_hz
            * (double)frame / (double)sample_rate;
        const double sample = (double)samples[frame * (size_t)channels + channel];
        real += sample * cos(phase);
        imaginary -= sample * sin(phase);
    }
    return frames > 0u ? 2.0 * hypot(real, imaginary) / (double)frames : 0.0;
}

static void test_adaa_harmonics_and_channel_link(void) {
    const size_t frames = 48000u;
    const unsigned channels = 2u;
    float *samples = (float *)malloc(frames * (size_t)channels * sizeof(float));
    size_t frame;
    require(samples != NULL, "allocate deterministic stereo fixture");
    for (frame = 0u; frame < frames; ++frame) {
        const float value = (float)(0.60 * sin(
            2.0 * 3.14159265358979323846 * 1000.0
            * (double)frame / 48000.0));
        samples[frame * 2u] = value;
        samples[frame * 2u + 1u] = value;
    }

    require(pl_audio_apply_adaa_saturation_interleaved(
                samples, frames, channels, 3.0, 1.0) == 0,
            "valid stereo ADAA request should pass");
    require(tone_amplitude(samples, frames, channels, 0u, 48000u, 3000.0) > 0.005,
            "ADAA soft saturation should produce measurable upper harmonics");
    for (frame = 0u; frame < frames; ++frame) {
        require(samples[frame * 2u] == samples[frame * 2u + 1u],
                "identical L/R channels must remain sample-identical");
        require(isfinite((double)samples[frame * 2u]) &&
                isfinite((double)samples[frame * 2u + 1u]),
                "ADAA output must remain finite");
    }
    free(samples);
}

static void test_eight_channel_support(void) {
    float samples[128u * 8u];
    size_t index;
    for (index = 0u; index < 128u * 8u; ++index)
        samples[index] = (float)(0.2 * sin((double)index * 0.07));
    require(pl_audio_apply_adaa_saturation_interleaved(
                samples, 128u, 8u, 1.5, 0.2) == 0,
            "the interleaved kernel should support the mastering engine's eight-channel bound");
}

static void test_invalid_requests_are_transactional(void) {
    float samples[8] = {0.1f, -0.1f, 0.2f, -0.2f, 0.3f, -0.3f, 0.4f, -0.4f};
    float original[8];
    memcpy(original, samples, sizeof(samples));
    require(pl_audio_apply_adaa_saturation_interleaved(
                samples, 4u, 2u, 1.5, 1.01) == -1,
            "out-of-range wet mix must be rejected");
    require(memcmp(samples, original, sizeof(samples)) == 0,
            "invalid arguments must not mutate samples");

    samples[3] = NAN;
    memcpy(original, samples, sizeof(samples));
    require(pl_audio_apply_adaa_saturation_interleaved(
                samples, 4u, 2u, 1.5, 0.5) == -1,
            "non-finite input must be rejected");
    require(memcmp(samples, original, sizeof(samples)) == 0,
            "non-finite input must not partially mutate the buffer");
}

static void test_zero_mix_is_bit_transparent(void) {
    float samples[6] = {0.1f, -0.2f, 0.3f, -0.4f, 0.5f, -0.6f};
    float original[6];
    memcpy(original, samples, sizeof(samples));
    require(pl_audio_apply_adaa_saturation_interleaved(
                samples, 3u, 2u, 8.0, 0.0) == 0,
            "zero wet mix is a valid bypass request");
    require(memcmp(samples, original, sizeof(samples)) == 0,
            "zero wet mix must preserve every input bit");
}

int main(void) {
    test_adaa_harmonics_and_channel_link();
    test_eight_channel_support();
    test_invalid_requests_are_transactional();
    test_zero_mix_is_bit_transparent();
    puts("Pytyliki C11 ADAA saturation tests passed.");
    return EXIT_SUCCESS;
}
