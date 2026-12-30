#include "generation_intelligence.hpp"

#include <algorithm>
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

ventu::Parameters shortLoopParameters() {
    ventu::Parameters parameters;
    parameters.sampleRate = 22050;
    parameters.bpm = 110;
    parameters.bars = 1;
    parameters.variations = 1;
    parameters.lowPassHz = 9000;
    parameters.seed = 0x13579BDF;
    return parameters;
}

void testCandidateBudgetValidation() {
    ventu::GenerationIntelligenceOptions options;
    std::string error;

    options.candidateCount = 0u;
    require(!ventu::validateGenerationIntelligenceOptions(options, error),
            "zero candidates must be rejected");

    options.candidateCount = ventu::kMaximumGenerationCandidates + 1u;
    require(!ventu::validateGenerationIntelligenceOptions(options, error),
            "candidate budgets above the hard limit must be rejected");

    options.candidateCount = 3u;
    options.mutationStepPercent = 0;
    require(!ventu::validateGenerationIntelligenceOptions(options, error),
            "zero mutation step must be rejected");

    options.mutationStepPercent = 8;
    require(ventu::validateGenerationIntelligenceOptions(options, error),
            "a bounded candidate budget and mutation step must be accepted");
}

void testSearchProducesDeterministicAuditedCandidates() {
    const auto parameters = shortLoopParameters();
    ventu::GenerationIntelligenceOptions options;
    options.candidateCount = 3u;
    options.intent = ventu::GenerationIntent::Punch;

    const auto first = ventu::optimizeGeneration(parameters, options);
    const auto second = ventu::optimizeGeneration(parameters, options);

    require(first.valid && second.valid,
            "valid generation settings should produce a selected candidate");
    require(first.candidates.size() == 3u,
            "the search must evaluate exactly the requested number of candidates");
    require(first.audio.channels == 2 && first.audio.sampleRate == parameters.sampleRate,
            "the selected audio must retain the requested stereo format and sample rate");
    require(!first.audio.samples.empty(),
            "the selected candidate must contain rendered samples");
    require(first.candidates[0].candidateId == "baseline",
            "candidate zero must preserve the baseline parameters");
    require(first.candidates[1].parameters.densityPercent ==
                std::max(0, parameters.densityPercent - options.mutationStepPercent),
            "candidate one must apply the documented negative density mutation");
    require(first.candidates[2].parameters.densityPercent ==
                std::min(100, parameters.densityPercent + options.mutationStepPercent),
            "candidate two must apply the documented positive density mutation");
    require(first.candidates[0].valid && first.candidates[1].valid &&
                first.candidates[2].valid,
            "every rendered candidate must carry a valid quality assessment");
    require(first.selectedCandidateIndex < first.candidates.size(),
            "the selected candidate index must reference an evaluated candidate");
    require(first.audio.samples == second.audio.samples &&
                first.selectedCandidateIndex == second.selectedCandidateIndex &&
                std::abs(first.selectedScore - second.selectedScore) < 1.0e-12,
            "the same parameters, options and seed must produce the same selection");
    require(first.candidates[first.selectedCandidateIndex].quality.valid,
            "the selected result must retain its complete quality evidence");
}

void testInvalidGenerationSettingsFailWithoutPartialSelection() {
    auto parameters = shortLoopParameters();
    parameters.bars = 0;

    const auto result = ventu::optimizeGeneration(parameters);
    require(!result.valid,
            "invalid generator settings must not produce a selected result");
    require(result.audio.samples.empty(),
            "failed optimization must not publish a partial audio candidate");
    require(!result.error.empty(),
            "failed optimization must return a useful diagnostic");
}
}

int main() {
    testCandidateBudgetValidation();
    testSearchProducesDeterministicAuditedCandidates();
    testInvalidGenerationSettingsFailWithoutPartialSelection();
    std::cout << "VentuSample generation intelligence tests passed.\n";
    return 0;
}
