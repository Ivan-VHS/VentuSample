#include "generation_advisor.hpp"

#include <cstdlib>
#include <iostream>
#include <string>

namespace {
void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

ventu::Parameters compactParameters() {
    ventu::Parameters parameters;
    parameters.target = ventu::Target::Drums;
    parameters.sampleRate = 22050;
    parameters.lowPassHz = 10000;
    parameters.bpm = 120;
    parameters.bars = 1;
    parameters.variations = 1;
    parameters.microHumanize = false;
    parameters.seed = 2468;
    return parameters;
}

void testBriefAnalysis() {
    const auto base = compactParameters();
    const auto advice = ventu::adviseGeneration(
        "Harlem Dipset East Coast beat, 147 BPM, heavy and wide drums", base);
    require(advice.valid, "recognised brief should produce valid settings");
    require(advice.parameters.style == ventu::Style::HarlemDipTrap,
            "Harlem and Dipset terms should select the Harlem profile");
    require(advice.parameters.bpm == 147, "explicit BPM should be preserved exactly");
    require(advice.parameters.target == ventu::Target::Drums,
            "drum intent should select the drum target");
    require(advice.parameters.saturationPercent > base.saturationPercent,
            "weight intent should increase saturation conservatively");
    require(advice.parameters.stereoPercent > base.stereoPercent,
            "wide intent should increase stereo width moderately");
    require(!advice.matchedTerms.empty(), "advisor should expose matched intent terms");
    require(advice.parameters.seed == base.seed,
            "creative advice must preserve the original deterministic seed");
}

void testUnknownAndOversizedBriefs() {
    const auto base = compactParameters();
    const auto unknown = ventu::adviseGeneration("make it sound good", base);
    require(unknown.valid && unknown.parameters.bpm == base.bpm
            && unknown.parameters.style == base.style,
            "unknown brief should preserve the user's current settings");
    require(!unknown.recommendations.empty(),
            "unknown brief should explain what production tags would help");
    const auto oversized = ventu::adviseGeneration(std::string(2049u, 'x'), base);
    require(!oversized.valid, "oversized brief must be rejected");
}

void testBoundedDeterministicImprovement() {
    const auto parameters = compactParameters();
    ventu::GenerationImprovementOptions options;
    options.candidateLimit = 4u;
    const auto first = ventu::improveGeneration(parameters, options);
    require(first.valid, "self-improvement should render and measure the baseline");
    require(first.candidatesEvaluated >= 1u && first.candidatesEvaluated <= 4u,
            "self-improvement must respect its candidate budget");
    require(first.bestScore >= first.baselineScore,
            "selected candidate must never score below the untouched baseline");
    require(first.selectedParameters.seed == parameters.seed,
            "parameter search must keep deterministic seed provenance");

    const auto second = ventu::improveGeneration(parameters, options);
    require(second.valid, "repeated self-improvement should remain valid");
    require(second.bestScore == first.bestScore
            && second.selectedParameters.saturationPercent
                == first.selectedParameters.saturationPercent
            && second.selectedParameters.stereoPercent
                == first.selectedParameters.stereoPercent,
            "identical inputs must produce the same best-of result");
}

void testCandidateBudgetValidation() {
    const auto parameters = compactParameters();
    ventu::GenerationImprovementOptions options;
    options.candidateLimit = 9u;
    const auto result = ventu::improveGeneration(parameters, options);
    require(!result.valid, "candidate limits above the hard cap must be rejected");
}

} // namespace

int main() {
    testBriefAnalysis();
    testUnknownAndOversizedBriefs();
    testBoundedDeterministicImprovement();
    testCandidateBudgetValidation();
    std::cout << "VentuSample generation advisor tests passed.\n";
    return 0;
}
