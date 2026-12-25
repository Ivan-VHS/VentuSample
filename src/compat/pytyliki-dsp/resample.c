#include "resample.h"

#include <float.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define VENTU_MIN_SAMPLE_RATE 8000u
#define VENTU_MAX_SAMPLE_RATE 192000u
#define VENTU_SINC_TAPS 64u
#define VENTU_SINC_PHASES 1024u
#define VENTU_SINC_RADIUS ((double)VENTU_SINC_TAPS * 0.5)
#define VENTU_SINC_LEFT ((int)(VENTU_SINC_TAPS / 2u) - 1)
#define VENTU_SINC_PI 3.14159265358979323846264338327950288

static int resample_input_valid(
    const pl_audio_buffer *input,
    unsigned target_sample_rate,
    const pl_audio_buffer *output
) {
    if (input == NULL || output == NULL || input == output ||
        input->samples == NULL || input->frames == 0u ||
        input->frames > (size_t)PL_AUDIO_MAX_FRAMES ||
        (input->channels != 1u && input->channels != 2u) ||
        input->sample_rate < VENTU_MIN_SAMPLE_RATE ||
        input->sample_rate > VENTU_MAX_SAMPLE_RATE ||
        target_sample_rate < VENTU_MIN_SAMPLE_RATE ||
        target_sample_rate > VENTU_MAX_SAMPLE_RATE ||
        output->samples != NULL || output->frames != 0u ||
        output->sample_rate != 0u || output->channels != 0u) {
        return 0;
    }

    if (input->frames > SIZE_MAX / (size_t)input->channels) {
        return 0;
    }

    const size_t sample_count = input->frames * (size_t)input->channels;
    for (size_t index = 0u; index < sample_count; ++index) {
        if (!isfinite((double)input->samples[index])) {
            return 0;
        }
    }
    return 1;
}

static double normalized_sinc(double value) {
    if (fabs(value) < 1.0e-12) return 1.0;
    const double angle = VENTU_SINC_PI * value;
    return sin(angle) / angle;
}

static int build_sinc_coefficients(double *coefficients, double cutoff) {
    if (coefficients == NULL || !isfinite(cutoff) ||
        cutoff <= 0.0 || cutoff > 1.0) {
        return 0;
    }

    for (size_t phase = 0u; phase < VENTU_SINC_PHASES; ++phase) {
        const double fraction = (double)phase / (double)VENTU_SINC_PHASES;
        double sum = 0.0;
        double *phase_coefficients =
            coefficients + phase * (size_t)VENTU_SINC_TAPS;

        for (size_t tap = 0u; tap < VENTU_SINC_TAPS; ++tap) {
            const int offset = (int)tap - VENTU_SINC_LEFT;
            const double distance = fraction - (double)offset;
            const double window_position = distance / VENTU_SINC_RADIUS;
            double window = 0.0;

            if (fabs(window_position) < 1.0) {
                window = 0.42
                    + 0.5 * cos(VENTU_SINC_PI * window_position)
                    + 0.08 * cos(2.0 * VENTU_SINC_PI * window_position);
            }

            const double coefficient =
                cutoff * normalized_sinc(cutoff * distance) * window;
            if (!isfinite(coefficient)) return 0;
            phase_coefficients[tap] = coefficient;
            sum += coefficient;
        }

        if (!isfinite(sum) || fabs(sum) < 1.0e-12) return 0;
        const double inverse_sum = 1.0 / sum;
        for (size_t tap = 0u; tap < VENTU_SINC_TAPS; ++tap) {
            phase_coefficients[tap] *= inverse_sum;
            if (!isfinite(phase_coefficients[tap])) return 0;
        }
    }
    return 1;
}

int ventu_audio_resample_linear(
    const pl_audio_buffer *input,
    unsigned target_sample_rate,
    pl_audio_buffer *output
) {
    pl_audio_buffer converted = {0};
    double frame_ratio;
    double rounded_frames;
    size_t output_frames;
    size_t output_samples;

    if (input == NULL || output == NULL || input == output ||
        input->samples == NULL || input->frames == 0u ||
        input->frames > (size_t)PL_AUDIO_MAX_FRAMES ||
        (input->channels != 1u && input->channels != 2u) ||
        input->sample_rate < VENTU_MIN_SAMPLE_RATE ||
        input->sample_rate > VENTU_MAX_SAMPLE_RATE ||
        target_sample_rate < VENTU_MIN_SAMPLE_RATE ||
        target_sample_rate > VENTU_MAX_SAMPLE_RATE ||
        output->samples != NULL || output->frames != 0u ||
        output->sample_rate != 0u || output->channels != 0u) {
        return -1;
    }

    for (size_t index = 0u; index < input->frames * input->channels; ++index) {
        if (!isfinite((double)input->samples[index])) {
            return -1;
        }
    }

    frame_ratio = (double)target_sample_rate / (double)input->sample_rate;
    rounded_frames = floor((double)input->frames * frame_ratio + 0.5);
    if (!isfinite(rounded_frames) || rounded_frames < 1.0 ||
        rounded_frames > (double)PL_AUDIO_MAX_FRAMES) {
        return -1;
    }

    output_frames = (size_t)rounded_frames;
    if (output_frames > SIZE_MAX / input->channels) {
        return -1;
    }
    output_samples = output_frames * input->channels;
    if (output_samples > SIZE_MAX / sizeof(*converted.samples)) {
        return -1;
    }

    converted.samples = (float *)malloc(output_samples * sizeof(*converted.samples));
    if (converted.samples == NULL) {
        return -2;
    }
    converted.frames = output_frames;
    converted.sample_rate = target_sample_rate;
    converted.channels = input->channels;

    for (size_t frame = 0u; frame < output_frames; ++frame) {
        const double source_position = (double)frame *
            (double)input->sample_rate / (double)target_sample_rate;
        size_t first = (size_t)source_position;
        double fraction = source_position - (double)first;
        size_t second;

        if (first >= input->frames - 1u) {
            first = input->frames - 1u;
            second = first;
            fraction = 0.0;
        } else {
            second = first + 1u;
        }

        for (unsigned channel = 0u; channel < input->channels; ++channel) {
            const size_t first_index = first * input->channels + channel;
            const size_t second_index = second * input->channels + channel;
            const double left = (double)input->samples[first_index];
            const double right = (double)input->samples[second_index];
            const double value = left + (right - left) * fraction;
            if (!isfinite(value)) {
                pl_audio_free(&converted);
                return -1;
            }
            converted.samples[frame * input->channels + channel] = (float)value;
        }
    }

    *output = converted;
    return 0;
}

int ventu_audio_resample_sinc(
    const pl_audio_buffer *input,
    unsigned target_sample_rate,
    pl_audio_buffer *output
) {
    pl_audio_buffer converted = {0};
    double frame_ratio;
    double rounded_frames;
    double cutoff;
    size_t output_frames;
    size_t output_samples;
    double *coefficients = NULL;

    if (!resample_input_valid(input, target_sample_rate, output)) {
        return -1;
    }

    frame_ratio = (double)target_sample_rate / (double)input->sample_rate;
    rounded_frames = floor((double)input->frames * frame_ratio + 0.5);
    if (!isfinite(rounded_frames) || rounded_frames < 1.0 ||
        rounded_frames > (double)PL_AUDIO_MAX_FRAMES) {
        return -1;
    }

    output_frames = (size_t)rounded_frames;
    if (output_frames > SIZE_MAX / (size_t)input->channels) {
        return -1;
    }
    output_samples = output_frames * (size_t)input->channels;
    if (output_samples > SIZE_MAX / sizeof(*converted.samples)) {
        return -1;
    }

    converted.samples = (float *)malloc(output_samples * sizeof(*converted.samples));
    if (converted.samples == NULL) {
        return -2;
    }
    converted.frames = output_frames;
    converted.sample_rate = target_sample_rate;
    converted.channels = input->channels;

    if (target_sample_rate == input->sample_rate) {
        memcpy(converted.samples, input->samples,
               output_samples * sizeof(*converted.samples));
        *output = converted;
        return 0;
    }

    if (target_sample_rate < input->sample_rate) {
        cutoff = frame_ratio * 0.94;
    } else {
        cutoff = 1.0;
    }

    coefficients = (double *)malloc(
        (size_t)VENTU_SINC_PHASES * (size_t)VENTU_SINC_TAPS *
        sizeof(*coefficients)
    );
    if (coefficients == NULL) {
        pl_audio_free(&converted);
        return -2;
    }
    if (!build_sinc_coefficients(coefficients, cutoff)) {
        free(coefficients);
        pl_audio_free(&converted);
        return -1;
    }

    for (size_t frame = 0u; frame < output_frames; ++frame) {
        const double source_position = (double)frame *
            (double)input->sample_rate / (double)target_sample_rate;
        size_t source_center = (size_t)floor(source_position);
        const double fraction = source_position - (double)source_center;
        size_t phase = (size_t)floor(
            fraction * (double)VENTU_SINC_PHASES + 0.5
        );

        if (phase == (size_t)VENTU_SINC_PHASES) {
            ++source_center;
            phase = 0u;
        }

        const double *phase_coefficients =
            coefficients + phase * (size_t)VENTU_SINC_TAPS;
        for (unsigned channel = 0u; channel < input->channels; ++channel) {
            double accumulator = 0.0;
            for (size_t tap = 0u; tap < VENTU_SINC_TAPS; ++tap) {
                const int offset = (int)tap - VENTU_SINC_LEFT;
                int64_t source_frame = (int64_t)source_center + (int64_t)offset;
                if (source_frame < 0) source_frame = 0;
                if ((uint64_t)source_frame >= (uint64_t)input->frames) {
                    source_frame = (int64_t)(input->frames - 1u);
                }
                const size_t source_index =
                    (size_t)source_frame * (size_t)input->channels +
                    (size_t)channel;
                accumulator +=
                    (double)input->samples[source_index] * phase_coefficients[tap];
            }

            if (!isfinite(accumulator) || fabs(accumulator) > (double)FLT_MAX) {
                free(coefficients);
                pl_audio_free(&converted);
                return -1;
            }
            converted.samples[frame * (size_t)input->channels +
                              (size_t)channel] = (float)accumulator;
        }
    }

    free(coefficients);
    *output = converted;
    return 0;
}
