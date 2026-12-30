#pragma once

#include "generator.hpp"
#include "sample_quality.hpp"

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace ventu {

struct GenerationAdvice final {
    bool valid{false};
    Parameters parameters{};
    std::string summary;
    std::vector<std::string> matchedTerms;
    std::vector<std::string> recommendations;
};

// Deterministic, local brief analysis. It does not call a remote model or alter files.
[[nodiscard]] GenerationAdvice adviseGeneration(
    std::string_view creativeBrief, const Parameters& current);

struct GenerationImprovementOptions final {
    // Includes the untouched baseline; hard-capped to eight total renders.
    unsigned candidateLimit{6u};
    double minimumScoreGain{1.0};
    SampleQualityProfile qualityProfile{};
};

struct GenerationImprovementResult final {
    bool valid{false};
    bool improved{false};
    std::string message;
    unsigned candidatesEvaluated{0u};
    std::uint32_t baselineScore{0u};
    std::uint32_t bestScore{0u};
    Parameters selectedParameters{};
    SampleQualityReport baselineQuality{};
    SampleQualityReport bestQuality{};
    std::vector<std::string> changes;
};

// Bounded best-of search over the existing deterministic renderer.
// Source audio is read-only; no files are written and the caller's parameters
// are never modified. Neural inference and network access are not involved.
[[nodiscard]] GenerationImprovementResult improveGeneration(
    const Parameters& base,
    const GenerationImprovementOptions& options = {},
    const AudioBuffer* sourceSample = nullptr);

} // namespace ventu
