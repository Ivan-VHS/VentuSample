#include "generation_intelligence.hpp"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <vector>

namespace {

void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

void testDeterministicBoundedCandidateSearch() {
    ventu::Parameters parameters;
    parameters.sampleRate = 22050;
    parameters.lowPassHz = 10000;
    parameters.bpm = 120;
    parameters.bars = 1;
    parameters.variations = 1;
    parameters.microHumanize = false;
    parameters.target = ventu::Target::FullLoop;

    const auto original = parameters;
    const ventu::GenerationIntelligenceOptions options{3u, 70u};
    const auto first = ventu::optimizeGeneration(parameters, options);
    const auto second = ventu::optimizeGeneration(parameters, options);

    require(first.valid, "a valid local candidate search should complete");
    require(first.candidates.size() == 3u, "the candidate budget should be respected");
    require(first.selectedCandidate < first.candidates.size(),
            "the selected candidate index must be valid");
    require(first.quality.valid, "the selected render should have a quality report");
    require(parameters.densityPercent == original.densityPercent &&
            parameters.gritPercent == original.gritPercent &&
            parameters.saturationPercent == original.saturationPercent &&
            parameters.stereoPercent == original.stereoPercent,
            "candidate search must not mutate caller settings");
    require(first.recommendedParameters.densityPercent ==
                second.recommendedParameters.densityPercent &&
            first.recommendedParameters.gritPercent ==
                second.recommendedParameters.gritPercent &&
            first.recommendedParameters.saturationPercent ==
                second.recommendedParameters.saturationPercent &&
            first.recommendedParameters.stereoPercent ==
                second.recommendedParameters.stereoPercent &&
            first.candidates[first.selectedCandidate].technicalScore ==
                second.candidates[second.selectedCandidate].technicalScore,
            "candidate ranking and recommendations must be deterministic");
}

void testSourceSampleIsReadOnlyAndRateMatched() {
    ventu::Parameters parameters;
    parameters.sampleRate = 22050;
    parameters.lowPassHz = 10000;
    parameters.bpm = 120;
    parameters.bars = 1;
    parameters.variations = 1;
    parameters.target = ventu::Target::FullLoop;
    parameters.sourceMixPercent = 35;

    ventu::AudioBuffer source;
    source.sampleRate = parameters.sampleRate;
    source.channels = 2;
    source.samples.resize(22050u * 2u);
    for (std::size_t frame = 0u; frame < 22050u; ++frame) {
        const float value = static_cast<float>(
            0.2 * std::sin(2.0 * 3.14159265358979323846 * 220.0 *
                           static_cast<double>(frame) / source.sampleRate));
        source.samples[frame * 2u] = value;
        source.samples[frame * 2u + 1u] = value;
    }
    const auto original = source.samples;
    const auto report = ventu::optimizeGeneration(
        parameters, ventu::GenerationIntelligenceOptions{2u, 70u}, &source);
    require(report.valid, "a valid source sample should participate in local comparison");
    require(source.samples == original, "candidate comparison must not mutate source audio");

    source.sampleRate = 44100;
    const auto rejected = ventu::optimizeGeneration(parameters, {}, &source);
    require(!rejected.valid, "implicit source resampling must be rejected");
}

void testInvalidBudgetsAndUnsupportedKitAggregation() {
    ventu::Parameters parameters;
    const auto noCandidates = ventu::optimizeGeneration(
        parameters, ventu::GenerationIntelligenceOptions{0u, 75u});
    require(!noCandidates.valid, "zero candidate budget must be rejected");

    const auto excessiveBudget = ventu::optimizeGeneration(
        parameters, ventu::GenerationIntelligenceOptions{9u, 75u});
    require(!excessiveBudget.valid, "candidate budget above eight must be rejected");
    const auto zeroThreshold = ventu::optimizeGeneration(
        parameters, ventu::GenerationIntelligenceOptions{1u, 0u});
    require(!zeroThreshold.valid, "a zero technical threshold must be rejected");

    parameters.target = ventu::Target::OneShotKit;
    const auto kit = ventu::optimizeGeneration(parameters);
    require(!kit.valid && kit.message.find("kit-level aggregate") != std::string::npos,
            "one-shot kits must not be represented by a misleading single-hit score");
}

} // namespace

int main() {
    testDeterministicBoundedCandidateSearch();
    testSourceSampleIsReadOnlyAndRateMatched();
    testInvalidBudgetsAndUnsupportedKitAggregation();
    std::cout << "VentuSample generation intelligence tests passed.\n";
    return 0;
}
