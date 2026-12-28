#include "dsp.h"
#include "resample.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <math.h>
#include <stdlib.h>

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
    return 0;
}
