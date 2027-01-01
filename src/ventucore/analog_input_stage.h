#ifndef VENTUCORE_ANALOG_INPUT_STAGE_H
#define VENTUCORE_ANALOG_INPUT_STAGE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define VENTUCORE_ANALOG_MAX_CHANNELS 8u

typedef struct VentuCoreAnalogInputStage {
    double high_pass_coefficient;
    double drive;
    double saturation_mix;
    double previous_input[VENTUCORE_ANALOG_MAX_CHANNELS];
    double previous_output[VENTUCORE_ANALOG_MAX_CHANNELS];
    double previous_saturation_input[VENTUCORE_ANALOG_MAX_CHANNELS];
    uint32_t sample_rate;
    uint32_t channels;
    uint32_t has_previous;
    uint32_t prepared;
} VentuCoreAnalogInputStage;

// Preparation is a control-thread operation. The stage has fixed storage,
// performs no allocation, and keeps filter/ADAA state across process blocks.
int ventucore_analog_input_stage_prepare(
    VentuCoreAnalogInputStage* stage,
    uint32_t sample_rate,
    uint32_t channels,
    double high_pass_hz,
    double drive,
    double saturation_mix);

void ventucore_analog_input_stage_reset(VentuCoreAnalogInputStage* stage);

// Processes interleaved float samples in place. Input is validated before
// any sample or state is changed. Returns 0 on success, -1 on invalid input.
int ventucore_analog_input_stage_process(
    VentuCoreAnalogInputStage* stage,
    float* interleaved_samples,
    size_t frames);

#ifdef __cplusplus
}
#endif

#endif
