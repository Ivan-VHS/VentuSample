#pragma once

#include "reference_analysis.hpp"
#include "sample_quality.hpp"

#include <atomic>
#include <cstddef>
#include <string>
#include <vector>

namespace ventu {

inline constexpr std::size_t kMaxGenerationIntelligenceCandidates = 8u;

// The explicit score weights must total exactly 100.
struct GenerationScoreProfile final {
    unsigned technicalWeightPercent{55u};
    unsigned dynamicsWeightPercent{10u};
    unsigned punchWeightPercent{15u};
    unsigned lowEndWeightPercent{15u};
    unsigned stereoWeightPercent{5u};

    double targetCrestDb{9.0};
    double crestToleranceDb{8.0};
    double targetAttackToBodyRatio{1.0};
    double attackTolerance{1.0};
    double targetLowBandRatio{0.42};
    double lowBandTolerance{0.45};
    double targetStereoCorrelation{0.65};
    double stereoTolerance{1.25};
};

struct GenerationIntelligenceOptions final {
    std::size_t candidateCount{4u};
    int firstVariation{0};
    SampleQualityProfile qualityProfile{};
    SampleQualityOptions qualityOptions{};
    GenerationScoreProfile scoreProfile{};

    // Optional local reference. Conditioning is explicit and read-only.
    const AudioBuffer* referenceAudio{nullptr};
    bool conditionFromReference{false};
    ReferenceApplyOptions referenceOptions{true, true, true, true, false, 28};

    // Synchronous search control. Intended for an offline worker, never a
    // device or real-time render callback.
    const std::atomic_bool* cancelRequested{nullptr};
};

struct GenerationCandidateEvidence final {
    int variation{0};
    bool valid{false};
    bool qualityPassed{false};
    double compositeScore{0.0};
    double technicalScore{0.0};
    double dynamicsScore{0.0};
    double punchScore{0.0};
    double lowEndScore{0.0};
    double stereoScore{0.0};
    SampleQualityReport quality;
    std::string error;
};

struct GenerationIntelligenceResult final {
    bool valid{false};
    bool cancelled{false};
    bool referenceApplied{false};
    bool qualityGatePassed{false};
    SampleQualityProfile qualityProfile{};
    SampleQualityOptions qualityOptions{};
    int recommendedVariation{-1};
    std::size_t recommendedIndex{static_cast<std::size_t>(-1)};
    double recommendedScore{0.0};
    Parameters effectiveParameters;
    std::vector<GenerationCandidateEvidence> candidates;
    std::string message;
};

[[nodiscard]] bool validateGenerationIntelligenceOptions(
    const GenerationIntelligenceOptions& options,
    std::string& error);

// Renders and scores a bounded set of deterministic variations. PCM is
// released after measurement; only compact evidence is retained. Passing
// quality-gate candidates are preferred over failing candidates.
[[nodiscard]] GenerationIntelligenceResult evaluateGenerationIntelligence(
    const Parameters& parameters,
    const GenerationIntelligenceOptions& options = {},
    const AudioBuffer* sourceSample = nullptr);

// Re-renders the selected variation with the exact effective parameters.
// Only a candidate with converged, warning-free quality evidence may be exported.
// The re-render is measured again before output is replaced.
[[nodiscard]] bool renderRecommendedCandidate(
    const GenerationIntelligenceResult& result,
    const AudioBuffer* sourceSample,
    AudioBuffer& output,
    std::string& error);

} // namespace ventu
