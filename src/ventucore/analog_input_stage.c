#include "analog_input_stage.h"

#include <math.h>
#include <string.h>

static double stable_log_cosh(double value) {
    const double magnitude = fabs(value);
    return magnitude + log1p(exp(-2.0 * magnitude)) - 0.69314718055994530942;
}

static double adaa_tanh(double input, double previous, double drive, int has_previous) {
    if (!has_previous) return tanh(drive * input) / drive;

    const double delta = input - previous;
    const double scale = fmax(1.0, fmax(fabs(input), fabs(previous)));
    if (fabs(delta) <= 1.0e-9 * scale)
        return tanh(drive * (input + previous) * 0.5) / drive;

    const double current_primitive = stable_log_cosh(drive * input) / (drive * drive);
    const double previous_primitive = stable_log_cosh(drive * previous) / (drive * drive);
    return (current_primitive - previous_primitive) / delta;
}

int ventucore_analog_input_stage_prepare(
    VentuCoreAnalogInputStage* stage,
    uint32_t sample_rate,
    uint32_t channels,
    double high_pass_hz,
    double drive,
    double saturation_mix) {
    if (stage == NULL || sample_rate < 8000u || sample_rate > 384000u ||
        channels == 0u || channels > VENTUCORE_ANALOG_MAX_CHANNELS ||
        !isfinite(high_pass_hz) || high_pass_hz < 0.0 ||
        high_pass_hz > (double)sample_rate * 0.1 ||
        !isfinite(drive) || drive < 1.0 || drive > 8.0 ||
        !isfinite(saturation_mix) || saturation_mix < 0.0 || saturation_mix > 1.0)
        return -1;

    memset(stage, 0, sizeof(*stage));
    stage->sample_rate = sample_rate;
    stage->channels = channels;
    stage->drive = drive;
    stage->saturation_mix = saturation_mix;
    stage->high_pass_coefficient = high_pass_hz > 0.0
        ? exp(-2.0 * 3.14159265358979323846 * high_pass_hz / (double)sample_rate)
        : 0.0;
    stage->prepared = 1u;
    return 0;
}

void ventucore_analog_input_stage_reset(VentuCoreAnalogInputStage* stage) {
    if (stage == NULL) return;
    memset(stage->previous_input, 0, sizeof(stage->previous_input));
    memset(stage->previous_output, 0, sizeof(stage->previous_output));
    memset(stage->previous_saturation_input, 0, sizeof(stage->previous_saturation_input));
    stage->has_previous = 0u;
}

int ventucore_analog_input_stage_process(
    VentuCoreAnalogInputStage* stage,
    float* interleaved_samples,
    size_t frames) {
    size_t sample_count;
    size_t index;

    if (stage == NULL || stage->prepared != 1u || interleaved_samples == NULL ||
        frames == 0u || stage->channels == 0u ||
        frames > SIZE_MAX / (size_t)stage->channels)
        return -1;

    sample_count = frames * (size_t)stage->channels;
    for (index = 0u; index < sample_count; ++index) {
        if (!isfinite((double)interleaved_samples[index])) return -1;
    }

    for (size_t frame = 0u; frame < frames; ++frame) {
        for (uint32_t channel = 0u; channel < stage->channels; ++channel) {
            const size_t sample_index = frame * (size_t)stage->channels + (size_t)channel;
            const double input = (double)interleaved_samples[sample_index];
            double conditioned = input;

            if (stage->high_pass_coefficient > 0.0) {
                conditioned = stage->high_pass_coefficient *
                    (stage->previous_output[channel] + input - stage->previous_input[channel]);
                stage->previous_input[channel] = input;
                stage->previous_output[channel] = conditioned;
            }

            if (stage->saturation_mix > 0.0) {
                const double shaped = adaa_tanh(
                    conditioned, stage->previous_saturation_input[channel],
                    stage->drive, (stage->has_previous & (1u << channel)) != 0u);
                conditioned += (shaped - conditioned) * stage->saturation_mix;
            }

            stage->previous_input[channel] = input;
            stage->previous_saturation_input[channel] = conditioned;
            stage->has_previous |= (1u << channel);
            interleaved_samples[sample_index] = (float)conditioned;
        }
    }
    return 0;
}
