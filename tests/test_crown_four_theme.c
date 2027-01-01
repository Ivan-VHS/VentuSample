#include "ventusample/crown_four_theme.h"

#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

static void test_two_bar_duration_and_signal(void)
{
    const size_t expected = ventu_crown_four_theme_frame_count(22050u);
    assert(expected > 94000u && expected < 95000u);
    assert(ventu_crown_four_theme_frame_count(44100u) == 0u);

    float *samples = (float *)calloc(expected * 2u, sizeof(float));
    assert(samples != NULL);
    size_t rendered = 0u;
    assert(ventu_crown_four_theme_render(samples, expected, 22050u, &rendered) == 0);
    assert(rendered == expected);

    float peak = 0.0f;
    size_t nonzero = 0u;
    for (size_t i = 0u; i < rendered * 2u; ++i) {
        assert(isfinite(samples[i]));
        if (samples[i] != 0.0f) ++nonzero;
        const float magnitude = fabsf(samples[i]);
        if (magnitude > peak) peak = magnitude;
    }
    assert(nonzero > rendered);
    assert(peak > 0.08f && peak <= 0.28f);
    free(samples);
}

static void test_capacity_and_error_contract(void)
{
    const size_t expected = ventu_crown_four_theme_frame_count(22050u);
    float output[16] = {0.0f};
    size_t rendered = 123u;

    assert(ventu_crown_four_theme_render(output, 4u, 22050u, &rendered) == 2);
    assert(rendered == 0u);
    for (size_t i = 0u; i < 8u; ++i) assert(output[i] == 0.0f);

    assert(ventu_crown_four_theme_render(output, expected, 44100u, &rendered) == 1);
    assert(rendered == 0u);
    assert(ventu_crown_four_theme_render(NULL, expected, 22050u, &rendered) == 1);
    assert(rendered == 0u);
    assert(ventu_crown_four_theme_render(output, 16u, 22050u, NULL) == 1);
}

static void test_render_is_deterministic(void)
{
    const size_t count = ventu_crown_four_theme_frame_count(22050u);
    float *first = (float *)calloc(count * 2u, sizeof(float));
    float *second = (float *)calloc(count * 2u, sizeof(float));
    assert(first != NULL && second != NULL);
    size_t a = 0u;
    size_t b = 0u;
    assert(ventu_crown_four_theme_render(first, count, 22050u, &a) == 0);
    assert(ventu_crown_four_theme_render(second, count, 22050u, &b) == 0);
    assert(a == b);
    for (size_t i = 0u; i < count * 2u; ++i) assert(first[i] == second[i]);
    free(second);
    free(first);
}

int main(void)
{
    test_two_bar_duration_and_signal();
    test_capacity_and_error_contract();
    test_render_is_deterministic();
    puts("ventusample-crown-four-theme:PASS");
    return 0;
}
