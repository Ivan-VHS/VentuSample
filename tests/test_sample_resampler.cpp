#include "sample_resampler.hpp"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <vector>

namespace {

constexpr double kPi = 3.14159265358979323846264338327950288;

void require(bool condition, const char* message)
{
    if (!condition) {
        std::cerr << message << '\n';
        std::exit(1);
    }
}

double projectedAmplitude(const std::vector<double>& samples, double cyclesPerFrame)
{
    double real = 0.0;
    double imaginary = 0.0;
    for (std::size_t frame = 0u; frame < samples.size(); ++frame) {
        const double phase = 2.0 * kPi * cyclesPerFrame * static_cast<double>(frame);
        real += samples[frame] * std::cos(phase);
        imaginary -= samples[frame] * std::sin(phase);
    }
    return 2.0 * std::hypot(real, imaginary) / static_cast<double>(samples.size());
}

std::vector<float> makeTone(std::size_t frames, double cyclesPerFrame)
{
    std::vector<float> samples(frames);
    for (std::size_t frame = 0u; frame < frames; ++frame) {
        samples[frame] = static_cast<float>(0.5 * std::sin(
            2.0 * kPi * cyclesPerFrame * static_cast<double>(frame)));
    }
    return samples;
}

void testDownsamplingPreservesPassband()
{
    constexpr std::size_t outputFrames = 8192u;
    constexpr double sourceStep = 2.0;
    constexpr double sourceFrequency = 0.08;
    const auto source = makeTone(32768u, sourceFrequency);
    std::vector<double> output;
    output.reserve(outputFrames);

    for (std::size_t frame = 0u; frame < outputFrames; ++frame) {
        output.push_back(ventu::sampleWindowedSinc(
            source.data(), source.size(), 1u, 0u,
            static_cast<double>(frame) * sourceStep, sourceStep));
    }

    const double measured = projectedAmplitude(output, sourceFrequency * sourceStep);
    require(std::abs(measured - 0.5) < 0.002,
            "windowed-sinc downsampling should preserve in-band amplitude");
}

void testDownsamplingSuppressesAliasing()
{
    constexpr std::size_t outputFrames = 8192u;
    constexpr double sourceStep = 2.0;
    constexpr double sourceFrequency = 0.33;
    constexpr double outputAliasFrequency = 1.0 - sourceFrequency * sourceStep;
    const auto source = makeTone(32768u, sourceFrequency);
    std::vector<double> filtered;
    std::vector<double> linear;
    filtered.reserve(outputFrames);
    linear.reserve(outputFrames);

    for (std::size_t frame = 0u; frame < outputFrames; ++frame) {
        const double position = static_cast<double>(frame) * sourceStep;
        filtered.push_back(ventu::sampleWindowedSinc(
            source.data(), source.size(), 1u, 0u, position, sourceStep));
        linear.push_back(static_cast<double>(source[static_cast<std::size_t>(position)]));
    }

    const double filteredAlias = projectedAmplitude(filtered, outputAliasFrequency);
    const double linearAlias = projectedAmplitude(linear, outputAliasFrequency);
    require(linearAlias > 0.49,
            "unfiltered decimation fixture should expose the expected aliased tone");
    require(filteredAlias < 0.005,
            "32-tap windowed-sinc resampling should strongly suppress out-of-band aliasing");
}

void testStereoChannelsAndInvalidInput()
{
    std::vector<float> source(256u * 2u);
    for (std::size_t frame = 0u; frame < 256u; ++frame) {
        source[frame * 2u] = 0.25F;
        source[frame * 2u + 1u] = -0.5F;
    }

    const double left = ventu::sampleWindowedSinc(
        source.data(), 256u, 2u, 0u, 127.25, 1.0);
    const double right = ventu::sampleWindowedSinc(
        source.data(), 256u, 2u, 1u, 127.25, 1.0);
    require(std::abs(left - 0.25) < 1.0e-6,
            "stereo left channel should be interpolated independently");
    require(std::abs(right + 0.5) < 1.0e-6,
            "stereo right channel should be interpolated independently");
    require(ventu::sampleWindowedSinc(nullptr, 256u, 2u, 0u, 10.0, 1.0) == 0.0,
            "null sample storage should safely return silence");
    require(ventu::sampleWindowedSinc(source.data(), 256u, 2u, 2u, 10.0, 1.0) == 0.0,
            "out-of-range channel should safely return silence");
    require(ventu::sampleWindowedSinc(source.data(), 256u, 2u, 0u, 10.0, 0.0) == 0.0,
            "non-positive source step should safely return silence");
}

} // namespace

int main()
{
    testDownsamplingPreservesPassband();
    testDownsamplingSuppressesAliasing();
    testStereoChannelsAndInvalidInput();
    std::cout << "VentuSample source resampler quality tests passed.\n";
    return 0;
}
