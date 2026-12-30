#include "dsp.h"
#include "resample.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

static double signal_rms(const float *samples, size_t frames) {
    double energy = 0.0;
    for (size_t i = 0u; i < frames; ++i) {
        const double value = (double)samples[i];
        energy += value * value;
    }
    return sqrt(energy / (double)frames);
}

static void test_sinc_resample_passband(void) {
    pl_audio_buffer input = {0};
    pl_audio_buffer output = {0};
    const size_t frames = 8192u;
    input.frames = frames;
    input.sample_rate = 48000u;
    input.channels = 1u;
    input.samples = (float *)malloc(frames * sizeof(float));
    assert(input.samples != NULL);
    for (size_t i = 0u; i < frames; ++i) {
        input.samples[i] = (float)(0.5 * sin(2.0 * 3.14159265358979323846 *
            1000.0 * (double)i / (double)input.sample_rate));
    }
    assert(ventu_audio_resample_sinc(&input, 24000u, &output) == 0);
    assert(output.sample_rate == 24000u && output.channels == 1u);
    assert(output.frames == 4096u);
    /* Ignore the finite filter's edge transient; pass-band gain should be near unity. */
    assert(signal_rms(output.samples + 128u, output.frames - 256u) > 0.34);
    assert(signal_rms(output.samples + 128u, output.frames - 256u) < 0.37);
    pl_audio_free(&input);
    pl_audio_free(&output);
}

static void test_sinc_resample_rejects_aliases_and_preserves_dc(void) {
    pl_audio_buffer input = {0};
    pl_audio_buffer output = {0};
    const size_t frames = 16384u;
    input.frames = frames;
    input.sample_rate = 48000u;
    input.channels = 1u;
    input.samples = (float *)malloc(frames * sizeof(float));
    assert(input.samples != NULL);
    for (size_t i = 0u; i < frames; ++i) {
        input.samples[i] = (float)(0.7 * sin(2.0 * 3.14159265358979323846 *
            16000.0 * (double)i / (double)input.sample_rate));
    }
    assert(ventu_audio_resample_sinc(&input, 24000u, &output) == 0);
    assert(output.frames == 8192u);
    /* 16 kHz is above the 24 kHz output Nyquist; alias energy must be suppressed. */
    assert(signal_rms(output.samples + 128u, output.frames - 256u) < 0.005);
    pl_audio_free(&input);
    pl_audio_free(&output);

    memset(&input, 0, sizeof(input));
    memset(&output, 0, sizeof(output));
    input.frames = 257u;
    input.sample_rate = 44100u;
    input.channels = 1u;
    input.samples = (float *)malloc(input.frames * sizeof(float));
    assert(input.samples != NULL);
    for (size_t i = 0u; i < input.frames; ++i) input.samples[i] = 0.25f;
    assert(ventu_audio_resample_sinc(&input, 96000u, &output) == 0);
    for (size_t i = 0u; i < output.frames; ++i)
        assert(fabs((double)output.samples[i] - 0.25) < 1e-5);
    pl_audio_free(&input);
    pl_audio_free(&output);
}

static void test_sinc_resample_failure_is_transactional(void) {
    pl_audio_buffer input = {0};
    pl_audio_buffer output = {0};
    input.frames = 4u;
    input.sample_rate = 48000u;
    input.channels = 1u;
    input.samples = (float *)malloc(input.frames * sizeof(float));
    assert(input.samples != NULL);
    for (size_t i = 0u; i < input.frames; ++i) input.samples[i] = 0.1f;
    input.samples[2] = NAN;
    assert(ventu_audio_resample_sinc(&input, 24000u, &output) != 0);
    assert(output.samples == NULL && output.frames == 0u &&
           output.sample_rate == 0u && output.channels == 0u);
    pl_audio_free(&input);
}

int main(void) {
    pl_audio_buffer input = {0};
    pl_audio_buffer output = {0};
    input.frames = 4u;
    input.sample_rate = 8000u;
    input.channels = 1u;
    input.samples = (float *)malloc(input.frames * sizeof(float));
    assert(input.samples != NULL);
    input.samples[0] = 0.0f;
    input.samples[1] = 1.0f;
    input.samples[2] = 0.0f;
    input.samples[3] = -1.0f;

    assert(ventu_audio_resample_linear(&input, 16000u, &output) == 0);
    assert(output.sample_rate == 16000u);
    assert(output.channels == 1u);
    assert(output.frames == 8u);
    assert(fabs((double)output.samples[1] - 0.5) < 1e-6);
    assert(ventu_audio_resample_linear(&input, 7999u, &(pl_audio_buffer){0}) != 0);

    /* Reject non-finite samples without publishing a partial output buffer. */
    {
        pl_audio_buffer invalid = {0};
        pl_audio_buffer untouched = {0};
        float bad_samples[] = {0.0f, NAN, 0.5f, -0.5f};
        invalid.samples = bad_samples;
        invalid.frames = 4u;
        invalid.sample_rate = 8000u;
        invalid.channels = 1u;
        assert(ventu_audio_resample_linear(&invalid, 16000u, &untouched) != 0);
        assert(untouched.samples == NULL);
        assert(untouched.frames == 0u);
        assert(untouched.sample_rate == 0u);
        assert(untouched.channels == 0u);
    }

    /* In-place conversion is deliberately unsupported and must be rejected. */
    assert(ventu_audio_resample_linear(&input, 16000u, &input) != 0);
    assert(input.frames == 4u && input.sample_rate == 8000u);

    pl_audio_free(&input);
    pl_audio_free(&output);
    test_sinc_resample_passband();
    test_sinc_resample_rejects_aliases_and_preserves_dc();
    test_sinc_resample_failure_is_transactional();
    return 0;
}
