#pragma once

#include "sample_quality.hpp"

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace ventu {

inline constexpr std::size_t kMaximumGenerationCandidates = 12u;

enum class GenerationIntent : std::uint8_t {
    Balanced,
    Punch,
    Warm,
    Wide
};

struct GenerationIntelligenceOptions {
    std::size_t candidateCount{9u};
    int variationOffset{0};
    int mutationStepPercent{8};
    GenerationIntent intent{GenerationIntent::Balanced};
    SampleQualityProfile qualityProfile{};
    SampleQualityOptions qualityOptions{};
};

struct GenerationCandidateAssessment {
    std::string candidateId;
    int variation{0};
    Parameters parameters;
    bool valid{false};
    double score{-1.0};
    double intentFitScore{0.0};
    SampleQualityReport quality;
    std::string message;
};

struct GenerationIntelligenceResult {
    bool valid{false};
    std::size_t selectedCandidateIndex{0u};
    double selectedScore{-1.0};
    Parameters selectedParameters;
    AudioBuffer audio;
    SampleQualityReport quality;
    std::vector<GenerationCandidateAssessment> candidates;
    bool cancelled{false};
    std::string error;
};

bool validateGenerationIntelligenceOptions(
    const GenerationIntelligenceOptions& options,
    std::string& error);

GenerationIntelligenceResult optimizeGeneration(
    const Parameters& parameters,
    const GenerationIntelligenceOptions& options = {},
    const AudioBuffer* sourceSample = nullptr,
    const std::atomic_bool* cancelRequested = nullptr);

} // namespace ventu
