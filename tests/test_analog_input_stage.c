#include "ventucore/analog_input_stage.h"

#include <assert.h>
#include <math.h>
#include <stddef.h>
#include <stdio.h>

static void test_bypass_is_transparent(void) {
    VentuCoreAnalogInputStage stage;
    float samples[] = {0.25f, -0.25f, 0.75f, -0.75f, -0.1f, 0.1f};
    const float expected[] = {0.25f, -0.25f, 0.75f, -0.75f, -0.1f, 0.1f};

    assert(ventucore_analog_input_stage_prepare(&stage, 48000u, 2u, 0.0, 1.0, 0.0) == 0);
    assert(ventucore_analog_input_stage_process(&stage, samples, 3u) == 0);
    for (size_t i = 0u; i < 6u; ++i) assert(samples[i] == expected[i]);
}

static void test_adaa_stage_is_finite_and_reduces_large_peaks(void) {
    VentuCoreAnalogInputStage stage;
    float samples[] = {1.4f, -1.4f, 0.8f, -0.8f, 1.2f, -1.2f};
    const float input_peak = 1.4f;

    assert(ventucore_analog_input_stage_prepare(&stage, 48000u, 2u, 0.0, 3.0, 1.0) == 0);
    assert(ventucore_analog_input_stage_process(&stage, samples, 3u) == 0);
    assert(fabsf(samples[0]) < input_peak);
    assert(fabsf(samples[1]) < input_peak);
    for (size_t i = 0u; i < 6u; ++i) assert(isfinite((double)samples[i]));
    assert(samples[0] == -samples[1]);
    assert(samples[2] == -samples[3]);
}

static void test_high_pass_removes_dc_and_state_crosses_blocks(void) {
    VentuCoreAnalogInputStage stage;
    float first[] = {0.25f, 0.25f, 0.25f, 0.25f};
    float second[] = {0.25f, 0.25f, 0.25f, 0.25f};

    assert(ventucore_analog_input_stage_prepare(&stage, 48000u, 1u, 20.0, 1.0, 0.0) == 0);
    assert(ventucore_analog_input_stage_process(&stage, first, 4u) == 0);
    assert(ventucore_analog_input_stage_process(&stage, second, 4u) == 0);
    assert(fabsf(second[3]) < fabsf(first[0]));
    ventucore_analog_input_stage_reset(&stage);
    assert(ventucore_analog_input_stage_process(&stage, first, 4u) == 0);
}

static void test_invalid_block_is_transactional(void) {
    VentuCoreAnalogInputStage stage;
    float samples[] = {0.1f, 0.2f, NAN, 0.4f};
    const float first = samples[0];

    assert(ventucore_analog_input_stage_prepare(&stage, 48000u, 2u, 0.0, 2.0, 0.5) == 0);
    assert(ventucore_analog_input_stage_process(&stage, samples, 2u) == -1);
    assert(samples[0] == first);
}

int main(void) {
    test_bypass_is_transparent();
    test_adaa_stage_is_finite_and_reduces_large_peaks();
    test_high_pass_removes_dc_and_state_crosses_blocks();
    test_invalid_block_is_transactional();
    puts("VENTUCORE_ANALOG_INPUT_STAGE:PASS");
    return 0;
}
