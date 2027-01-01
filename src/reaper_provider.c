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


#include "reaper/provider_sdk_v1.h"

static ReaperTypedStatus ventusample_sine_metric_handler(
    void *context, const ReaperTypedValue *arguments, size_t count, ReaperTypedValue *result
) {
    (void)context;
    if (arguments == NULL || result == NULL || count != 4U ||
        arguments[0].kind != REAPER_TYPED_U64 ||
        arguments[1].kind != REAPER_TYPED_U64 ||
        arguments[2].kind != REAPER_TYPED_U64 ||
        arguments[3].kind != REAPER_TYPED_U64 ||
        arguments[0].as.u64 > UINT32_MAX ||
        arguments[1].as.u64 > UINT32_MAX ||
        arguments[2].as.u64 > UINT32_MAX ||
        arguments[3].as.u64 > UINT32_MAX)
        return REAPER_TYPED_INVALID_ARGUMENT;
    const int64_t metric = ventusample_reaper_sine_metric_v1(
        (uint32_t)arguments[0].as.u64, (uint32_t)arguments[1].as.u64,
        (uint32_t)arguments[2].as.u64, (uint32_t)arguments[3].as.u64);
    if (metric < 0) return REAPER_TYPED_HANDLER_ERROR;
    result->kind = REAPER_TYPED_I64;
    result->flags = 0U;
    result->as.i64 = metric;
    return REAPER_TYPED_OK;
}

int32_t reaper_provider_register_v1(const ReaperProviderHostV1 *host) {
    static const ReaperTypedArgumentSpec args[] = {
        {.kind = REAPER_TYPED_U64}, {.kind = REAPER_TYPED_U64},
        {.kind = REAPER_TYPED_U64}, {.kind = REAPER_TYPED_U64}
    };
    static const ReaperTypedOperationSpec operation = {
        .domain = "dsp", .name = "sine_metric",
        .abi_major = 1U, .abi_minor = 0U, .required_capabilities = 0U,
        .arguments = args, .argument_count = 4U,
        .result = {.kind = REAPER_TYPED_I64},
        .handler = ventusample_sine_metric_handler, .context = NULL
    };
    static const ReaperProviderExportV1 provider_export = {
        .struct_size = (uint32_t)sizeof(ReaperProviderExportV1),
        .contract_suffix = "dsp.sine_metric",
        .domain = "dsp", .name = "sine_metric",
        .abi_major = 1U, .abi_minor = 0U, .effects = 0U,
        .operation = &operation
    };
    if (host == NULL || host->struct_size < (uint32_t)sizeof(*host) ||
        host->abi_version != REAPER_PROVIDER_SDK_ABI_VERSION ||
        host->identity == NULL || host->register_export == NULL)
        return REAPER_PROVIDER_SDK_ABI_MISMATCH;
    return host->register_export(host->context, &provider_export);
}
