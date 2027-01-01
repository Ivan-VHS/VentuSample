#ifndef IVHS_VENTUSAMPLE_ZIG_H
#define IVHS_VENTUSAMPLE_ZIG_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* ABI v1: 0 success, 1 null pointer, 2 empty input, 3 non-finite sample, 4 limit exceeded. */
uint32_t ivhs_ventusample_zig_abi_version(void);
uint8_t ivhs_ventusample_rms_f32(const float *samples, size_t count, float *out);
uint8_t ivhs_ventusample_rms_f64(const float *samples, size_t count, double *out);
#ifdef __cplusplus
}
#endif
#endif
