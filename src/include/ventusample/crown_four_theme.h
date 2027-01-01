#ifndef VENTUSAMPLE_CROWN_FOUR_THEME_H
#define VENTUSAMPLE_CROWN_FOUR_THEME_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define VENTU_CROWN_FOUR_THEME_ABI 1u
#define VENTU_CROWN_FOUR_THEME_SAMPLE_RATE 22050u
#define VENTU_CROWN_FOUR_THEME_BPM 112u
#define VENTU_CROWN_FOUR_THEME_BARS 2u

/* Deterministic original two-bar 8-bit loop; output is interleaved float stereo.
 * No allocation, files, random source, third-party samples or runtime plugins. */
size_t ventu_crown_four_theme_frame_count(uint32_t sample_rate_hz);

/* Returns 0 on success, 1 for invalid arguments/rate, 2 for insufficient output.
 * On every error, out_frame_count is reset to zero and the output is untouched. */
int ventu_crown_four_theme_render(
    float *stereo_output,
    size_t output_frame_capacity,
    uint32_t sample_rate_hz,
    size_t *out_frame_count);

#ifdef __cplusplus
}
#endif
#endif
