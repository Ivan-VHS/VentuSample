#include "generation_intelligence.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

namespace ventu {
namespace {

struct CandidateMutation {
    const char* id;
    int density;
    int saturation;
    int grit;
    int stereo;
    int swing;
};

constexpr CandidateMutation kMutations[] = {
    {"baseline", 0, 0, 0, 0, 0},
    {"density-down", -1, 0, 0, 0, 0},
    {"density-up", 1, 0, 0, 0, 0},
    {"saturation-down", 0, -1, 0, 0, 0},
    {"saturation-up", 0, 1, 0, 0, 0},
    {"grit-down", 0, 0, -1, 0, 0},
    {"grit-up", 0, 0, 1, 0, 0},
    {"stereo-down", 0, 0, 0, -1, 0},
    {"stereo-up", 0, 0, 0, 1, 0},
    {"swing-down", 0, 0, 0, 0, -1},
    {"swing-up", 0, 0, 0, 0, 1},
    {"density-and-saturation-up", 1, 1, 0, 0, 0}
};

int boundedPercent(int value) noexcept {
    return std::clamp(value, 0, 100);
}

Parameters makeCandidate(const Parameters& source,
                         const CandidateMutation& mutation,
                         int step) {
    Parameters candidate = source;
    candidate.densityPercent = boundedPercent(
        candidate.densityPercent + mutation.density * step);
    candidate.saturationPercent = boundedPercent(
        candidate.saturationPercent + mutation.saturation * step);
    candidate.gritPercent = boundedPercent(
        candidate.gritPercent + mutation.grit * step);
    candidate.stereoPercent = boundedPercent(
        candidate.stereoPercent + mutation.stereo * step);
    candidate.swingPercent = boundedPercent(
        candidate.swingPercent + mutation.swing * std::max(1, step / 2));
    return candidate;
}

double fitAround(double value, double target, double tolerance) noexcept {
    if (!std::isfinite(value) || !std::isfinite(target) ||
        !std::isfinite(tolerance) || tolerance <= 0.0) {
        return 50.0;
    }
    return std::clamp(100.0 - std::abs(value - target) / tolerance * 100.0,
                      0.0, 100.0);
}

double scoreIntentFit(const SampleQualityReport& quality,
                      GenerationIntent intent) noexcept {
    const double crestFit = fitAround(quality.crestDb, 10.0, 10.0);

    switch (intent) {
    case GenerationIntent::Balanced: {
        const double stereoFit = quality.stereoCorrelationValid
            ? fitAround(quality.stereoCorrelation, 0.70, 1.40)
            : 50.0;
        return crestFit * 0.65 + stereoFit * 0.35;
    }
    case GenerationIntent::Punch: {
        const double transientFit = fitAround(
            quality.attackToBodyRatio, 0.65, 0.75);
        return crestFit * 0.60 + transientFit * 0.40;
    }
    case GenerationIntent::Warm: {
        const double centroidFit = quality.spectrum.valid
            ? fitAround(quality.spectrum.centroidHz, 2600.0, 5200.0)
            : 50.0;
        const double lowEnergy = quality.spectrum.valid
            ? quality.spectrum.bandEnergyRatio[0] +
                  quality.spectrum.bandEnergyRatio[1]
            : 0.0;
        const double lowFit = quality.spectrum.valid
            ? fitAround(lowEnergy, 0.50, 0.50)
            : 50.0;
        return centroidFit * 0.65 + lowFit * 0.35;
    }
    case GenerationIntent::Wide: {
        const double correlationFit = quality.stereoCorrelationValid
            ? fitAround(quality.stereoCorrelation, 0.72, 0.80)
            : 50.0;
        const double monoFit = quality.monoFoldDownAvailable
            ? fitAround(quality.monoFoldDownRmsRatio, 0.80, 0.80)
            : 50.0;
        return correlationFit * 0.70 + monoFit * 0.30;
    }
    }
    return 50.0;
}

bool validIntent(GenerationIntent intent) noexcept {
    return intent == GenerationIntent::Balanced ||
           intent == GenerationIntent::Punch ||
           intent == GenerationIntent::Warm ||
           intent == GenerationIntent::Wide;
}

} // namespace

bool validateGenerationIntelligenceOptions(
    const GenerationIntelligenceOptions& options,
    std::string& error) {
    error.clear();
    if (options.candidateCount == 0u ||
        options.candidateCount > kMaximumGenerationCandidates) {
        error = "candidate count must be between 1 and 12.";
        return false;
    }
    if (options.variationOffset < 0 ||
        options.variationOffset >
            std::numeric_limits<int>::max() -
                static_cast<int>(options.candidateCount - 1u)) {
        error = "variation offset is outside the supported integer range.";
        return false;
    }
    if (options.mutationStepPercent < 1 ||
        options.mutationStepPercent > 20) {
        error = "mutation step must be between 1 and 20 percent.";
        return false;
    }
    if (!validIntent(options.intent)) {
        error = "generation intent is not supported.";
        return false;
    }
    if (!validateSampleQualitySettings(
            options.qualityProfile, options.qualityOptions, error)) {
        error = "invalid quality profile: " + error;
        return false;
    }
    return true;
}

GenerationIntelligenceResult optimizeGeneration(
    const Parameters& parameters,
    const GenerationIntelligenceOptions& options,
    const AudioBuffer* sourceSample,
    const std::atomic_bool* cancelRequested) {
    GenerationIntelligenceResult result;

    if (!validateGenerationIntelligenceOptions(options, result.error)) {
        return result;
    }

    const std::string parameterError = validate(parameters);
    if (!parameterError.empty()) {
        result.error = "invalid generation parameters: " + parameterError;
        return result;
    }

    result.candidates.reserve(options.candidateCount);

    for (std::size_t index = 0u; index < options.candidateCount; ++index) {
        if (cancelRequested && cancelRequested->load(std::memory_order_relaxed)) {
            result.valid = false;
            result.cancelled = true;
            result.audio = {};
            result.selectedScore = -1.0;
            result.error.clear();
            return result;
        }

        const auto& mutation = kMutations[index];
        GenerationCandidateAssessment assessment;
        assessment.candidateId = mutation.id;
        assessment.variation = options.variationOffset + static_cast<int>(index);
        assessment.parameters = makeCandidate(
            parameters, mutation, options.mutationStepPercent);

        const std::string candidateError = validate(assessment.parameters);
        if (!candidateError.empty()) {
            assessment.message = "candidate rejected: " + candidateError;
            result.candidates.push_back(std::move(assessment));
            continue;
        }

        AudioBuffer audio = render(
            assessment.parameters, assessment.variation, {}, sourceSample);
        if (audio.samples.empty() ||
            (audio.channels != 1 && audio.channels != 2) ||
            audio.sampleRate < 8000 || audio.sampleRate > 192000 ||
            audio.samples.size() % static_cast<std::size_t>(audio.channels) != 0u) {
            assessment.message = "renderer returned an empty or malformed audio buffer.";
            result.candidates.push_back(std::move(assessment));
            continue;
        }

        assessment.quality = analyzeSampleQuality(
            audio, options.qualityProfile, options.qualityOptions);
        if (!assessment.quality.valid) {
            assessment.message = assessment.quality.message.empty()
                ? "audio quality analysis rejected the rendered candidate."
                : assessment.quality.message;
            result.candidates.push_back(std::move(assessment));
            continue;
        }

        assessment.valid = true;
        assessment.intentFitScore = scoreIntentFit(
            assessment.quality, options.intent);
        assessment.score =
            static_cast<double>(assessment.quality.technicalScore) * 0.85 +
            assessment.intentFitScore * 0.15;
        assessment.message = assessment.quality.passed
            ? "rendered and passed the configured quality gate."
            : "rendered; quality evidence is valid but the configured quality gate did not pass.";

        const bool isFirstValid = !result.valid;
        const bool isBetter = assessment.score > result.selectedScore;
        if (isFirstValid || isBetter) {
            result.valid = true;
            result.selectedCandidateIndex = index;
            result.selectedScore = assessment.score;
            result.selectedParameters = assessment.parameters;
            result.audio = std::move(audio);
            result.quality = assessment.quality;
        }

        result.candidates.push_back(std::move(assessment));
    }

    if (!result.valid) {
        result.error = "no candidate produced an audio buffer with valid quality evidence.";
        return result;
    }

    result.error.clear();
    return result;
}

} // namespace ventu
