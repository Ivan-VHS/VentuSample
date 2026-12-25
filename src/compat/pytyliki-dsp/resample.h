#ifndef VENTUSAMPLE_RESAMPLE_H
#define VENTUSAMPLE_RESAMPLE_H

#include "dsp.h"

#ifdef __cplusplus
extern "C" {
#ifdef __cplusplus
}
#endif

#endif

/* Offline linear interpolation for preview-quality sample-rate conversion. */
int ventu_audio_resample_linear(
    const pl_audio_buffer *input,
    unsigned target_sample_rate,
    pl_audio_buffer *output
);

/*
 * Offline windowed-sinc sample-rate conversion for production exports.
 * Uses anti-alias filtering when downsampling. The caller owns the output.
 * Returns 0 on success, -1 for invalid input, and -2 on allocation failure.
 * The output is published only after the full conversion succeeds.
 */
int ventu_audio_resample_sinc(
    const pl_audio_buffer *input,
    unsigned target_sample_rate,
    pl_audio_buffer *output
);

#endif
