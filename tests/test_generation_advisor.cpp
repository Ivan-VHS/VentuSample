#include "generation_advisor.hpp"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string>

namespace {

void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << '\\n';
        std::exit(EXIT_FAILURE);
    }
}

ventu::AudioBuffer tone(double peak, bool antiPhase = false) {
    ventu::AudioBuffer audio;
    audio.sampleRate = 48000;
    audio.channels = 2;
    constexpr std::size_t frames = 48000u;
    audio.samples.resize(frames * 2u);
    for (std::size_t frame = 0u; frame < frames; ++frame) {
        const double time = static_cast<double>(frame) / 48000.0;
        const float left = static_cast<float>(
            peak * std::sin(2.0 * 3.14159265358979323846 * 997.0 * time));
        audio.samples[frame * 2u] = left;
        audio.samples[frame * 2u + 1u] = antiPhase ? -left : left;
    }
    return audio;
}

void testClippingProducesOnlyDownwardDriveChanges() {
    auto audio = tone(1.0);
    const auto original = audio.samples;
    ventu::Parameters parameters;
    parameters.saturationPercent = 50;
    parameters.gritPercent = 30;

    const auto report = ventu::adviseGeneration(audio, parameters);
    require(report.valid, "clipped audio should still produce a valid analysis report");
    require(report.hasParameterChanges(), "clipping should yield parameter advice");
    require(report.proposedParameters.saturationPercent < parameters.saturationPercent,
            "saturation advice must reduce drive");
    require(report.proposedParameters.gritPercent < parameters.gritPercent,
            "grit advice must reduce drive");
    require(report.proposedParameters.stereoPercent == parameters.stereoPercent,
            "clipping advice must not change unrelated stereo settings");
    require(audio.samples == original, "advisor must never modify the rendered source");
}

void testPhaseRiskProducesNarrowerStereoCandidate() {
    auto audio = tone(0.35, true);
    ventu::Parameters parameters;
    parameters.stereoPercent = 80;

    const auto report = ventu::adviseGeneration(audio, parameters);
    require(report.valid, "anti-phase audio should be analyzable");
    require(report.proposedParameters.stereoPercent < parameters.stereoPercent,
            "mono compatibility advice should narrow the stereo candidate");
    require(report.proposedParameters.stereoPercent >= 20,
            "stereo recommendation must remain within the safe lower bound");
    require(report.proposedParameters.style == parameters.style &&
            report.proposedParameters.seed == parameters.seed &&
            report.proposedParameters.bpm == parameters.bpm,
            "advisor must preserve creative identity and timing controls");
}

void testCleanSignalDoesNotReceiveUnnecessaryGainBoost() {
    auto audio = tone(0.2);
    ventu::Parameters parameters;
    parameters.normalizePeak = false;
    parameters.targetPeakDbfs = -1.0;

    const auto report = ventu::adviseGeneration(audio, parameters);
    require(report.valid, "clean audio should pass advisor preflight");
    require(report.proposedParameters.normalizePeak == parameters.normalizePeak,
            "advisor must not enable loudness normalization blindly");
    require(report.proposedParameters.targetPeakDbfs == parameters.targetPeakDbfs,
            "advisor must preserve the requested peak target");
    require(!report.hasParameterChanges(),
            "clean dual-mono test tone should not receive drive or width changes");
}

void testInvalidInputsFailClosed() {
    auto audio = tone(0.2);
    ventu::GenerationAdvisorOptions options;
    options.maximumRecommendations = 0u;
    auto report = ventu::adviseGeneration(audio, {}, options);
    require(!report.valid, "zero recommendation limit must be rejected");

    options.maximumRecommendations = 6u;
    audio.samples[2] = std::numeric_limits<float>::quiet_NaN();
    report = ventu::adviseGeneration(audio, {}, options);
    require(!report.valid, "non-finite source audio must be rejected");
    require(!report.hasParameterChanges(),
            "failed analysis must not return an applicable candidate");
}

} // namespace

int main() {
    testClippingProducesOnlyDownwardDriveChanges();
    testPhaseRiskProducesNarrowerStereoCandidate();
    testCleanSignalDoesNotReceiveUnnecessaryGainBoost();
    testInvalidInputsFailClosed();
    std::cout << "Ventu generation advisor tests passed\\n";
    return 0;
}
