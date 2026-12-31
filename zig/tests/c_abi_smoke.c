#include "analysis/signal_analysis_v1.h"
#include "ivhs_ventusample_zig.h"

int main(void) {
    const float samples[] = {0.1f, 0.2f, -0.3f, 0.4f, -0.5f};
    double rms = 0.0;
    ventusample_audio_buffer_view_v1 view = {samples, 5u, 48000u, 1u};
    ventusample_audio_analysis_v1 analysis = {0};

    if (ivhs_ventusample_zig_abi_version() != 1u) return 1;
    if (ivhs_ventusample_rms_f64(samples, 5u, &rms) != 0u) return 2;
    if (rms < 0.3316 || rms > 0.3318) return 3;
    if (ventusample_audio_analyze_v1(&view, &analysis) != VENTUSAMPLE_AUDIO_DSP_OK) return 4;
    if (analysis.rms < 0.3316 || analysis.rms > 0.3318) return 5;
    return 0;
}
