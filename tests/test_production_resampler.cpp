#include "production_resampler.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <vector>

namespace {
constexpr double kPi = 3.14159265358979323846;

void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

double projectedAmplitude(const std::vector<double>& samples,
                          std::size_t first,
                          std::size_t last,
                          double frequency,
                          double sampleRate) {
    double real = 0.0;
    double imaginary = 0.0;
    const std::size_t count = last - first;
    for (std::size_t frame = first; frame < last; ++frame) {
        const double phase = 2.0 * kPi * frequency
            * static_cast<double>(frame) / sampleRate;
        real += samples[frame] * std::cos(phase);
        imaginary -= samples[frame] * std::sin(phase);
    }
    return 2.0 * std::hypot(real, imaginary) / static_cast<double>(count);
}

ventu::AudioBuffer makeSine(double frequency, double rate, std::size_t frames,
                            int channels = 1) {
    ventu::AudioBuffer audio;
    audio.sampleRate = static_cast<int>(rate);
    audio.channels = channels;
    audio.samples.resize(frames * static_cast<std::size_t>(channels));
    for (std::size_t frame = 0; frame < frames; ++frame) {
        const float value = static_cast<float>(0.8 * std::sin(
            2.0 * kPi * frequency * static_cast<double>(frame) / rate));
        for (int channel = 0; channel < channels; ++channel) {
            audio.samples[frame * static_cast<std::size_t>(channels)
                          + static_cast<std::size_t>(channel)] =
                channel == 0 ? value : 0.0F;
        }
    }
    return audio;
}

void testDownsamplingRejectsFoldedHarmonics() {
    constexpr std::size_t inputFrames = 8192u;
    constexpr std::size_t outputFrames = inputFrames / 2u;
    auto source = makeSine(18000.0, 48000.0, inputFrames);

    ventu::ProductionResampler resampler;
    require(resampler.prepare(2.0), "2x source step should prepare");

    std::vector<double> output(outputFrames);
    for (std::size_t frame = 0; frame < outputFrames; ++frame) {
        output[frame] = resampler.sample(
            source, 0u, inputFrames, static_cast<double>(frame * 2u), 0u);
    }

    const double aliasAmplitude = projectedAmplitude(
        output, 64u, outputFrames - 64u, 6000.0, 24000.0);
    require(aliasAmplitude < 0.003,
            "18 kHz input must be strongly rejected before 24 kHz decimation");
}

void testPassbandAndStereoIsolation() {
    constexpr std::size_t inputFrames = 8192u;
    constexpr std::size_t outputFrames = inputFrames / 2u;
    auto source = makeSine(3000.0, 48000.0, inputFrames, 2);

    ventu::ProductionResampler resampler;
    require(resampler.prepare(2.0), "2x stereo source step should prepare");

    std::vector<double> left(outputFrames);
    double rightPeak = 0.0;
    for (std::size_t frame = 0; frame < outputFrames; ++frame) {
        const double position = static_cast<double>(frame * 2u);
        left[frame] = resampler.sample(source, 0u, inputFrames, position, 0u);
        rightPeak = std::max(rightPeak,
            std::abs(resampler.sample(source, 0u, inputFrames, position, 1u)));
    }

    const double passbandAmplitude = projectedAmplitude(
        left, 64u, outputFrames - 64u, 3000.0, 24000.0);
    require(passbandAmplitude > 0.78 && passbandAmplitude < 0.82,
            "in-band 3 kHz tone should retain its amplitude after 2x decimation");
    require(rightPeak < 1.0e-12,
            "left-channel energy must not leak into the right channel");
}

void testSliceBoundariesDoNotReadAdjacentChops() {
    ventu::AudioBuffer source;
    source.sampleRate = 48000;
    source.channels = 1;
    source.samples.assign(512u, -0.9F);
    std::fill(source.samples.begin() + 128, source.samples.begin() + 256, 0.25F);

    ventu::ProductionResampler resampler;
    require(resampler.prepare(2.0), "boundary sampler should prepare");
    for (std::size_t frame = 0; frame < 64u; ++frame) {
        const double value = resampler.sample(
            source, 128u, 128u, static_cast<double>(frame * 2u), 0u);
        require(std::abs(value - 0.25) < 1.0e-10,
                "sinc taps must clamp to the active slice, not adjacent slices");
    }
}

void testUnityStepPreservesSamplesExactly() {
    ventu::AudioBuffer source;
    source.sampleRate = 44100;
    source.channels = 2;
    source.samples = {0.125F, -0.75F, 0.333F, -0.222F, 0.0F, 0.875F};

    ventu::ProductionResampler resampler;
    require(resampler.prepare(1.0), "unity sample step should prepare");
    for (std::size_t frame = 0; frame < source.frames(); ++frame) {
        for (std::size_t channel = 0; channel < 2u; ++channel) {
            const double actual = resampler.sample(
                source, 0u, source.frames(), static_cast<double>(frame), channel);
            const double expected = source.samples[frame * 2u + channel];
            require(actual == expected,
                    "unity-rate source chops must preserve stored samples exactly");
        }
    }
}

void testInvalidRatiosAndRangesAreRejected() {
    ventu::ProductionResampler resampler;
    require(!resampler.prepare(0.0), "zero source step must fail");
    require(!resampler.prepare(-1.0), "negative source step must fail");
    require(!resampler.prepare(std::numeric_limits<double>::infinity()),
            "infinite source step must fail");
    require(!resampler.prepare(std::numeric_limits<double>::quiet_NaN()),
            "NaN source step must fail");
    require(!resampler.prepare(65.0), "unbounded source step must fail");

    ventu::AudioBuffer source;
    source.sampleRate = 48000;
    source.channels = 1;
    source.samples.assign(32u, 0.5F);
    require(resampler.prepare(1.0), "valid source step should recover after invalid prepare");
    require(resampler.sample(source, 31u, 2u, 0.0, 0u) == 0.0,
            "slice ranges beyond the source buffer must be rejected");
    require(resampler.sample(source, 0u, 32u, 0.0,
                             std::numeric_limits<std::size_t>::max()) == 0.0,
            "invalid channel indexes must be rejected");
}
}

int main() {
    testDownsamplingRejectsFoldedHarmonics();
    testPassbandAndStereoIsolation();
    testSliceBoundariesDoNotReadAdjacentChops();
    testUnityStepPreservesSamplesExactly();
    testInvalidRatiosAndRangesAreRejected();
    std::cout << "VentuSample production resampler tests passed.\n";
    return 0;
}
