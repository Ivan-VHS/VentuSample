#pragma once

#include "sample_quality.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace ventu {

struct GenerationIntelligenceOptions {
    unsigned candidateBudget{4u};
    unsigned minimumTechnicalScore{75u};
};

struct GenerationCandidateReport {
    unsigned ordinal{0u};
    unsigned technicalScore{0u};
    bool qualityGatePassed{false};
    bool cadenceAnalyzed{false};
    double cadenceAccuracyPercent{0.0};
    double truePeakDbtp{-120.0};
    int densityPercent{0};
    int gritPercent{0};
    int saturationPercent{0};
    int stereoPercent{0};
    std::string profile;
    std::string error;
};

struct GenerationIntelligenceReport {
    bool valid{false};
    bool qualityGatePassed{false};
    std::string message;
    Parameters recommendedParameters;
    std::size_t selectedCandidate{0u};
    SampleQualityReport quality;
    CadenceStats cadence;
    std::vector<GenerationCandidateReport> candidates;
    std::vector<std::string> recommendations;
};

// Deterministic, local candidate search. This is a transparent heuristic
// assistant, not neural inference or a claim of subjective musical judgment.
// It never changes the caller's parameters or source audio and never exports.
GenerationIntelligenceReport optimizeGeneration(
    const Parameters& parameters,
    const GenerationIntelligenceOptions& options = {},
    const AudioBuffer* sourceSample = nullptr
);

} // namespace ventu
