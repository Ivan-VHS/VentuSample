#include "generation_intelligence.hpp"

#include <atomic>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

namespace {

void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

ventu::AudioBuffer makeReference() {
    ventu::AudioBuffer audio;
    audio.sampleRate = 48000;
    audio.channels = 2;
    constexpr std::size_t frames = 48000u * 2u;
    audio.samples.resize(frames * 2u);
    for (std::size_t frame = 0u; frame < frames; ++frame) {
        const double time = static_cast<double>(frame) / 48000.0;
        const double pulse = (frame % 12000u) < 1800u ? 1.0 : 0.25;
        const float left = static_cast<float>(
            pulse * (0.20 * std::sin(2.0 * 3.141592653589793 * 110.0 * time) +
                    0.08 * std::sin(2.0 * 3.141592653589793 * 220.0 * time)));
        const float right = static_cast<float>(
            pulse * (0.19 * std::sin(2.0 * 3.141592653589793 * 110.0 * time) +
                    0.075 * std::sin(2.0 * 3.141592653589793 * 220.0 * time)));
        audio.samples[frame * 2u] = left;
        audio.samples[frame * 2u + 1u] = right;
    }
    return audio;
}

void testBoundedValidation() {
    ventu::GenerationIntelligenceOptions options;
    std::string error;
    require(ventu::validateGenerationIntelligenceOptions(options, error),
            "default generation intelligence options should be valid");

    options.candidateCount = ventu::kMaxGenerationIntelligenceCandidates + 1u;
    require(!ventu::validateGenerationIntelligenceOptions(options, error),
            "candidate search must reject an excessive candidate count");

    options.candidateCount = 2u;
    options.scoreProfile.stereoWeightPercent = 20u;
    require(!ventu::validateGenerationIntelligenceOptions(options, error),
            "score weights must total exactly one hundred");

    options.scoreProfile.stereoWeightPercent = 5u;
    options.scoreProfile.targetLowBandRatio = 1.5;
    require(!ventu::validateGenerationIntelligenceOptions(options, error),
            "low-band target must be a normalized ratio");

    options.scoreProfile.targetLowBandRatio = 0.42;
    options.conditionFromReference = true;
    require(!ventu::validateGenerationIntelligenceOptions(options, error),
            "reference conditioning must require an explicit reference buffer");
}

void testDeterministicCandidateRankingAndRerender() {
    ventu::Parameters parameters;
    parameters.seed = 1337;

    ventu::GenerationIntelligenceOptions options;
    options.candidateCount = 2u;
    options.firstVariation = 3;

    const auto first = ventu::evaluateGenerationIntelligence(parameters, options);
    const auto second = ventu::evaluateGenerationIntelligence(parameters, options);
    require(first.valid && second.valid,
            "valid generator settings should produce measurable candidates");
    require(first.candidates.size() == 2u && second.candidates.size() == 2u,
            "the configured bounded candidate count should be evaluated");
    require(first.recommendedIndex < first.candidates.size(),
            "the recommendation must point to an evaluated candidate");
    require(first.recommendedVariation == second.recommendedVariation,
            "repeated runs with identical seeds and settings must select the same variation");
    require(std::abs(first.recommendedScore - second.recommendedScore) < 1.0e-9,
            "candidate scores must be deterministic");

    ventu::AudioBuffer recommended;
    std::string error;
    if (first.qualityGatePassed) {
        require(ventu::renderRecommendedCandidate(first, nullptr, recommended, error),
                "a passing candidate should be reproducible on demand");
        const auto expected = ventu::render(
            first.effectiveParameters, first.recommendedVariation);
        require(!recommended.samples.empty() &&
                recommended.samples == expected.samples,
                "re-rendered recommendation must match the deterministic candidate");
    } else {
        require(!ventu::renderRecommendedCandidate(first, nullptr, recommended, error),
                "a non-passing candidate must never reach export");
        require(recommended.samples.empty(),
                "a blocked candidate must not replace the export buffer");
    }

    auto denied = first;
    denied.qualityGatePassed = false;
    ventu::AudioBuffer deniedOutput;
    require(!ventu::renderRecommendedCandidate(denied, nullptr, deniedOutput, error),
            "a false quality-gate result cannot bypass automatic export admission");
    require(deniedOutput.samples.empty(),
            "blocked candidate export must leave the destination untouched");
    auto warningCandidate = first;
    warningCandidate.qualityGatePassed = true;
    warningCandidate.candidates[warningCandidate.recommendedIndex].qualityPassed = true;
    warningCandidate.candidates[warningCandidate.recommendedIndex].quality.valid = true;
    warningCandidate.candidates[warningCandidate.recommendedIndex].quality.passed = true;
    warningCandidate.candidates[warningCandidate.recommendedIndex].quality.converged = true;
    warningCandidate.candidates[warningCandidate.recommendedIndex].quality.issues.push_back({
        "test.unresolved.warning", ventu::SampleQualitySeverity::Warning,
        "test", "unresolved warning", "must be blocked"
    });
    ventu::AudioBuffer warningOutput;
    require(!ventu::renderRecommendedCandidate(
                warningCandidate, nullptr, warningOutput, error),
            "a warning-bearing candidate must not pass through a true quality flag");
    require(warningOutput.samples.empty(),
            "warning-bearing candidates must not mutate the export buffer");
}

void testReferenceConditioningIsReadOnly() {
    ventu::Parameters parameters;
    parameters.seed = 2026;

    auto reference = makeReference();
    const auto original = reference.samples;
    ventu::GenerationIntelligenceOptions options;
    options.candidateCount = 1u;
    options.referenceAudio = &reference;
    options.conditionFromReference = true;

    const auto result = ventu::evaluateGenerationIntelligence(parameters, options);
    require(result.valid && result.referenceApplied,
            "a valid local reference should condition the generation parameters");
    require(reference.samples == original,
            "reference analysis and conditioning must never mutate the reference audio");
    require(result.effectiveParameters.bpm >= 20 &&
            result.effectiveParameters.bpm <= 400,
            "conditioned tempo must remain within a musical range");
}

void testCancellationBeforeRendering() {
    ventu::Parameters parameters;
    std::atomic_bool cancelled{true};
    ventu::GenerationIntelligenceOptions options;
    options.candidateCount = 2u;
    options.cancelRequested = &cancelled;

    const auto result = ventu::evaluateGenerationIntelligence(parameters, options);
    require(!result.valid && result.cancelled,
            "pre-cancelled searches must not render or fabricate a recommendation");
}

} // namespace

int main() {
    testBoundedValidation();
    testDeterministicCandidateRankingAndRerender();
    testReferenceConditioningIsReadOnly();
    testCancellationBeforeRendering();
    std::cout << "Ventu generation intelligence tests passed.\n";
    return EXIT_SUCCESS;
}
