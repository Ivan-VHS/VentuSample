#include "reaper_provider.h"

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

uint32_t ventusample_reaper_provider_abi_compatible_v1(uint32_t requested_abi) {
    return requested_abi == VENTUSAMPLE_REAPER_PROVIDER_ABI_VERSION ? UINT32_C(1) : UINT32_C(0);
}

int64_t ventusample_reaper_analyze_pcm_metric_v1(
    const float *samples,
    uint64_t frames,
    uint32_t sample_rate,
    uint32_t channels,
    uint32_t metric
) {
    ventusample_audio_buffer_view_v1 audio;
    ventusample_audio_analysis_v1 analysis;
    double value;
    double scale;

    if (samples == NULL || frames == 0U || frames > UINT64_C(20000000) ||
        (metric != VENTUSAMPLE_REAPER_METRIC_PEAK &&
         metric != VENTUSAMPLE_REAPER_METRIC_RMS &&
         metric != VENTUSAMPLE_REAPER_METRIC_CREST_MILLIDB)) {
        return INT64_C(-1);
    }
    audio.samples = samples;
    audio.frames = frames;
    audio.sample_rate = sample_rate;
    audio.channels = channels;
    if (ventusample_audio_analyze_v1(&audio, &analysis) != VENTUSAMPLE_AUDIO_DSP_OK) {
        return INT64_C(-2);
    }

    if (metric == VENTUSAMPLE_REAPER_METRIC_PEAK) {
        value = analysis.peak;
        scale = 1000000.0;
    } else if (metric == VENTUSAMPLE_REAPER_METRIC_RMS) {
        value = analysis.rms;
        scale = 1000000.0;
    } else {
        value = analysis.crest_db;
        scale = 1000.0;
    }

    if (!isfinite(value) || value < 0.0 || value > (double)INT64_MAX / scale) {
        return INT64_C(-3);
    }
    return (int64_t)(value * scale + 0.5);
}

int64_t ventusample_reaper_sine_metric_v1(
    uint32_t sample_rate,
    uint32_t frames,
    uint32_t frequency_hz,
    uint32_t metric
) {
    const double tau = 6.283185307179586476925286766559;
    float *samples;
    int64_t result;

    if (sample_rate < 8000U || sample_rate > 192000U ||
        frames < 64U || frames > 65536U ||
        frequency_hz == 0U || (uint64_t)frequency_hz * 2U >= sample_rate) {
        return INT64_C(-1);
    }
    if (metric != VENTUSAMPLE_REAPER_METRIC_PEAK &&
        metric != VENTUSAMPLE_REAPER_METRIC_RMS &&
        metric != VENTUSAMPLE_REAPER_METRIC_CREST_MILLIDB) {
        return INT64_C(-1);
    }
    samples = (float *)malloc((size_t)frames * sizeof(*samples));
    if (samples == NULL) return INT64_C(-4);

    for (uint32_t index = 0U; index < frames; ++index) {
        const double phase = tau * (double)frequency_hz * (double)index /
                             (double)sample_rate;
        samples[index] = (float)(0.5 * sin(phase));
    }
    result = ventusample_reaper_analyze_pcm_metric_v1(
        samples, frames, sample_rate, 1U, metric);
    free(samples);
    return result;
}
