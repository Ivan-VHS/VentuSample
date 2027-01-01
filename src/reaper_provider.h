#ifndef VENTUSAMPLE_REAPER_PROVIDER_H
#define VENTUSAMPLE_REAPER_PROVIDER_H

#include "analysis/signal_analysis_v1.h"

#include <stdint.h>

#if defined(_WIN32)
#  if defined(VENTUSAMPLE_REAPER_PROVIDER_BUILD)
#    define VENTUSAMPLE_REAPER_PROVIDER_API __declspec(dllexport)
#  else
#    define VENTUSAMPLE_REAPER_PROVIDER_API __declspec(dllimport)
#  endif
#else
#  define VENTUSAMPLE_REAPER_PROVIDER_API __attribute__((visibility("default")))
#endif

#ifdef __cplusplus
extern "C" {
#endif

#define VENTUSAMPLE_REAPER_PROVIDER_ABI_VERSION UINT32_C(1)
#define VENTUSAMPLE_REAPER_METRIC_PEAK UINT32_C(0)
#define VENTUSAMPLE_REAPER_METRIC_RMS UINT32_C(1)
#define VENTUSAMPLE_REAPER_METRIC_CREST_MILLIDB UINT32_C(2)

/* Direct C ABI for native peers that already own interleaved float PCM. */
VENTUSAMPLE_REAPER_PROVIDER_API uint32_t ventusample_reaper_provider_abi_compatible_v1(uint32_t requested_abi);
VENTUSAMPLE_REAPER_PROVIDER_API int64_t ventusample_reaper_analyze_pcm_metric_v1(
    const float *samples,
    uint64_t frames,
    uint32_t sample_rate,
    uint32_t channels,
    uint32_t metric
);

/* Deterministic synthetic-tone conformance path for the Reaper .rpr scalar ABI. */
VENTUSAMPLE_REAPER_PROVIDER_API int64_t ventusample_reaper_sine_metric_v1(
    uint32_t sample_rate,
    uint32_t frames,
    uint32_t frequency_hz,
    uint32_t metric
);

#ifdef __cplusplus
}
#endif

#endif
