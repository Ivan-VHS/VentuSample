#include "reaper_provider.h"

#include <assert.h>
#include <stdint.h>
#include <math.h>

int main(void) {
    assert(ventusample_reaper_provider_abi_compatible_v1(1U) == 1U);
    assert(ventusample_reaper_provider_abi_compatible_v1(2U) == 0U);

    /* Use an integral number of cycles: peak is 0.5 and RMS is 0.5 / sqrt(2). */
    const int64_t peak = ventusample_reaper_sine_metric_v1(
        48000U, 48000U, 1000U, VENTUSAMPLE_REAPER_METRIC_PEAK);
    const int64_t rms = ventusample_reaper_sine_metric_v1(
        48000U, 48000U, 1000U, VENTUSAMPLE_REAPER_METRIC_RMS);
    const int64_t crest = ventusample_reaper_sine_metric_v1(
        48000U, 48000U, 1000U, VENTUSAMPLE_REAPER_METRIC_CREST_MILLIDB);
    assert(peak >= 499000 && peak <= 501000);
    assert(rms >= 353000 && rms <= 355000);
    assert(crest >= 3000 && crest <= 3020);

    assert(ventusample_reaper_sine_metric_v1(7000U, 48000U, 1000U, 0U) == -1);
    assert(ventusample_reaper_sine_metric_v1(48000U, 32U, 1000U, 0U) == -1);
    assert(ventusample_reaper_sine_metric_v1(48000U, 48000U, 24000U, 0U) == -1);
    assert(ventusample_reaper_sine_metric_v1(48000U, 48000U, 1000U, 99U) == -1);

    {
        float mono[64];
        for (size_t index = 0U; index < 64U; ++index) {
            mono[index] = index < 32U ? 0.25f : -0.25f;
        }
        assert(ventusample_reaper_analyze_pcm_metric_v1(
            mono, 64U, 48000U, 1U, VENTUSAMPLE_REAPER_METRIC_PEAK) == 250000);
        assert(ventusample_reaper_analyze_pcm_metric_v1(
            mono, 64U, 48000U, 1U, VENTUSAMPLE_REAPER_METRIC_RMS) == 250000);
    }
    return 0;
}
