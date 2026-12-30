#pragma once

#include "generator.hpp"
#include "sample_quality.hpp"

#include <string>
#include <vector>

namespace ventu {

enum class GenerationAdviceKind {
    ParameterAdjustment,
    TruePeakProtection,
    DcOffsetCorrection,
    StereoCompatibility,
    LowEndReview,
    LoudnessReview
};

struct GenerationParameterChange {
    std::string parameter;
    int before{0};
    int after{0};
};

struct GenerationAdvice {
    std::string code;
    GenerationAdviceKind kind{GenerationAdviceKind::ParameterAdjustment};
    std::string rationale;
    double evidenceStrength{0.0};
    std::vector<GenerationParameterChange> changes;
};

struct GenerationAdvisorOptions {
    SampleQualityProfile qualityProfile{};
    unsigned maximumRecommendations{6u};
};

struct GenerationAdvisorReport {
    bool valid{false};
    std::string error;
    SampleQualityReport quality;
    Parameters proposedParameters;
    std::vector<GenerationAdvice> recommendations;

    [[nodiscard]] bool hasParameterChanges() const noexcept;
};

// Deterministic, local-only technical advice. The input PCM is never modified.
// The proposed parameters are a reviewable copy; no change is applied to the
// caller's project or source audio.
[[nodiscard]] GenerationAdvisorReport adviseGeneration(
    const AudioBuffer& renderedAudio,
    const Parameters& requestedParameters,
    const GenerationAdvisorOptions& options = {});

[[nodiscard]] const char* toString(GenerationAdviceKind kind) noexcept;

} // namespace ventu
