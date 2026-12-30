#include "generation_intelligence.hpp"

#include <algorithm>
#include <cmath>
#include <exception>
#include <limits>
#include <utility>

namespace ventu {
namespace {

double targetFit(double observed, double target, double tolerance) noexcept {
    if (!std::isfinite(observed) || !std::isfinite(target) ||
        !std::isfinite(tolerance) || tolerance <= 0.0) {
        return 0.0;
    }
    const double distance = std::abs(observed - target);
    return std::clamp(100.0 * (1.0 - distance / tolerance), 0.0, 100.0);
}

bool passesAutomaticQualityGate(const SampleQualityReport& report) noexcept {
    if (!report.valid || !report.passed || !report.converged) return false;
    return std::none_of(report.issues.begin(), report.issues.end(),
        [](const SampleQualityIssue& issue) {
            return issue.severity == SampleQualitySeverity::Warning ||
                   issue.severity == SampleQualitySeverity::Error;
        });
}

bool isBetterCandidate(const GenerationCandidateEvidence& candidate,
                       const GenerationCandidateEvidence& current) noexcept {
    if (candidate.qualityPassed != current.qualityPassed) {
        return candidate.qualityPassed;
    }
    return candidate.compositeScore > current.compositeScore;
}

void scoreCandidate(GenerationCandidateEvidence& candidate,
                    const GenerationScoreProfile& profile) noexcept {
    const auto& quality = candidate.quality;
    candidate.technicalScore = static_cast<double>(quality.technicalScore);
    candidate.dynamicsScore = targetFit(
        quality.crestDb, profile.targetCrestDb, profile.crestToleranceDb);
    candidate.punchScore = targetFit(
        quality.attackToBodyRatio, profile.targetAttackToBodyRatio,
        profile.attackTolerance);

    if (quality.spectrum.valid) {
        const double lowBand = quality.spectrum.bandEnergyRatio[0] +
                               quality.spectrum.bandEnergyRatio[1];
        candidate.lowEndScore = targetFit(
            lowBand, profile.targetLowBandRatio, profile.lowBandTolerance);
    } else {
        candidate.lowEndScore = 50.0; // Unavailable evidence remains neutral.
    }

    if (quality.channels <= 1 || !quality.stereoCorrelationValid) {
        candidate.stereoScore = 50.0; // Mono has no stereo-width penalty/bonus.
    } else {
        candidate.stereoScore = targetFit(
            quality.stereoCorrelation, profile.targetStereoCorrelation,
            profile.stereoTolerance);
    }

    const auto& weights = profile;
    const double weighted =
        candidate.technicalScore * static_cast<double>(weights.technicalWeightPercent) +
        candidate.dynamicsScore * static_cast<double>(weights.dynamicsWeightPercent) +
        candidate.punchScore * static_cast<double>(weights.punchWeightPercent) +
        candidate.lowEndScore * static_cast<double>(weights.lowEndWeightPercent) +
        candidate.stereoScore * static_cast<double>(weights.stereoWeightPercent);
    candidate.compositeScore = std::clamp(weighted / 100.0, 0.0, 100.0);
    candidate.qualityPassed = passesAutomaticQualityGate(quality);
    candidate.valid = true;
}

} // namespace

bool validateGenerationIntelligenceOptions(
    const GenerationIntelligenceOptions& options,
    std::string& error) {
    error.clear();

    if (options.candidateCount == 0u ||
        options.candidateCount > kMaxGenerationIntelligenceCandidates) {
        error = "candidate count must be between 1 and 8";
        return false;
    }
    if (options.firstVariation < 0 ||
        options.candidateCount - 1u >
            static_cast<std::size_t>(std::numeric_limits<int>::max() -
                                     options.firstVariation)) {
        error = "variation range must fit non-negative signed integer IDs";
        return false;
    }

    const auto& profile = options.scoreProfile;
    const unsigned weightTotal = profile.technicalWeightPercent +
                                 profile.dynamicsWeightPercent +
                                 profile.punchWeightPercent +
                                 profile.lowEndWeightPercent +
                                 profile.stereoWeightPercent;
    if (weightTotal != 100u ||
        profile.technicalWeightPercent > 100u ||
        profile.dynamicsWeightPercent > 100u ||
        profile.punchWeightPercent > 100u ||
        profile.lowEndWeightPercent > 100u ||
        profile.stereoWeightPercent > 100u) {
        error = "generation score weights must each be at most 100 and total exactly 100";
        return false;
    }

    if (!std::isfinite(profile.targetCrestDb) ||
        profile.targetCrestDb < 0.0 || profile.targetCrestDb > 60.0 ||
        !std::isfinite(profile.crestToleranceDb) ||
        profile.crestToleranceDb <= 0.0 || profile.crestToleranceDb > 60.0 ||
        !std::isfinite(profile.targetAttackToBodyRatio) ||
        profile.targetAttackToBodyRatio < 0.0 ||
        profile.targetAttackToBodyRatio > 20.0 ||
        !std::isfinite(profile.attackTolerance) ||
        profile.attackTolerance <= 0.0 || profile.attackTolerance > 20.0 ||
        !std::isfinite(profile.targetLowBandRatio) ||
        profile.targetLowBandRatio < 0.0 || profile.targetLowBandRatio > 1.0 ||
        !std::isfinite(profile.lowBandTolerance) ||
        profile.lowBandTolerance <= 0.0 || profile.lowBandTolerance > 1.0 ||
        !std::isfinite(profile.targetStereoCorrelation) ||
        profile.targetStereoCorrelation < -1.0 ||
        profile.targetStereoCorrelation > 1.0 ||
        !std::isfinite(profile.stereoTolerance) ||
        profile.stereoTolerance <= 0.0 || profile.stereoTolerance > 2.0) {
        error = "generation score targets or tolerances are outside supported ranges";
        return false;
    }

    if (options.conditionFromReference != (options.referenceAudio != nullptr)) {
        error = "reference audio must be supplied exactly when reference conditioning is enabled";
        return false;
    }

    return validateSampleQualitySettings(
        options.qualityProfile, options.qualityOptions, error);
}

GenerationIntelligenceResult evaluateGenerationIntelligence(
    const Parameters& parameters,
    const GenerationIntelligenceOptions& options,
    const AudioBuffer* sourceSample) {
    GenerationIntelligenceResult result;
    std::string error;

    if (!validateGenerationIntelligenceOptions(options, error)) {
        result.message = error;
        return result;
    }

    const std::string parameterError = validate(parameters);
    if (!parameterError.empty()) {
        result.message = "generation parameters are invalid: " + parameterError;
        return result;
    }

    result.effectiveParameters = parameters;
    result.qualityProfile = options.qualityProfile;
    result.qualityOptions = options.qualityOptions;
    if (options.conditionFromReference) {
        ReferenceAnalysis reference;
        if (!analyzeReference(*options.referenceAudio, reference, error)) {
            result.message = "reference analysis failed: " + error;
            return result;
        }
        applyReference(reference, result.effectiveParameters,
                       options.referenceOptions);
        const std::string conditionedError = validate(result.effectiveParameters);
        if (!conditionedError.empty()) {
            result.message = "reference conditioning produced invalid parameters: " +
                             conditionedError;
            return result;
        }
        result.referenceApplied = true;
    }

    result.candidates.reserve(options.candidateCount);
    bool haveRecommendation = false;
    std::size_t failedCandidates = 0u;

    for (std::size_t index = 0u; index < options.candidateCount; ++index) {
        if (options.cancelRequested != nullptr &&
            options.cancelRequested->load(std::memory_order_relaxed)) {
            result.cancelled = true;
            break;
        }

        GenerationCandidateEvidence evidence;
        evidence.variation = options.firstVariation + static_cast<int>(index);
        try {
            AudioBuffer candidateAudio = render(
                result.effectiveParameters, evidence.variation, {}, sourceSample);

            if (candidateAudio.samples.empty() || candidateAudio.channels < 1 ||
                candidateAudio.sampleRate < 1) {
                evidence.error = "generator returned an empty or malformed candidate";
            } else if (options.cancelRequested != nullptr &&
                       options.cancelRequested->load(std::memory_order_relaxed)) {
                result.cancelled = true;
                break;
            } else {
                evidence.quality = analyzeSampleQuality(
                    candidateAudio, options.qualityProfile, options.qualityOptions);
                if (!evidence.quality.valid) {
                    evidence.error = evidence.quality.message.empty()
                        ? "candidate audio could not be analysed"
                        : evidence.quality.message;
                } else {
                    scoreCandidate(evidence, options.scoreProfile);
                }
            }
        } catch (const std::exception& exception) {
            evidence.error = std::string("candidate render or analysis failed: ") +
                             exception.what();
        } catch (...) {
            evidence.error = "candidate render or analysis failed with an unknown error";
        }

        if (!evidence.valid) {
            ++failedCandidates;
        } else if (!haveRecommendation ||
                   isBetterCandidate(evidence,
                       result.candidates[result.recommendedIndex])) {
            result.recommendedIndex = result.candidates.size();
            result.recommendedVariation = evidence.variation;
            result.recommendedScore = evidence.compositeScore;
            result.qualityGatePassed = evidence.qualityPassed;
            haveRecommendation = true;
        }

        result.candidates.push_back(std::move(evidence));
    }

    result.valid = haveRecommendation;
    if (!result.valid) {
        result.message = result.cancelled
            ? "generation search was cancelled before a candidate could be evaluated"
            : "no candidate could be rendered and analysed";
        return result;
    }

    result.message = result.qualityGatePassed
        ? "recommended candidate passed the configured audio quality gate"
        : "BLOCKED: no generated candidate passed the automatic audio quality gate";
    if (failedCandidates > 0u) {
        result.message += " (" + std::to_string(failedCandidates) +
                          " candidate(s) could not be evaluated)";
    }
    if (result.cancelled) {
        result.message += "; search was cancelled after retaining the best completed result";
    }
    return result;
}

bool renderRecommendedCandidate(
    const GenerationIntelligenceResult& result,
    const AudioBuffer* sourceSample,
    AudioBuffer& output,
    std::string& error) {
    error.clear();
    if (!result.valid || !result.qualityGatePassed ||
        result.recommendedVariation < 0 ||
        result.recommendedIndex >= result.candidates.size() ||
        !result.candidates[result.recommendedIndex].valid ||
        !result.candidates[result.recommendedIndex].qualityPassed ||
        !passesAutomaticQualityGate(result.candidates[result.recommendedIndex].quality)) {
        error = "BLOCKED: no candidate passed the automatic quality gate";
        return false;
    }

    try {
        AudioBuffer candidate = render(
            result.effectiveParameters, result.recommendedVariation, {}, sourceSample);
        if (candidate.samples.empty() || candidate.channels < 1 ||
            candidate.sampleRate < 1) {
            error = "recommended candidate could not be re-rendered";
            return false;
        }
        const auto finalQuality = analyzeSampleQuality(
            candidate, result.qualityProfile, result.qualityOptions);
        if (!passesAutomaticQualityGate(finalQuality)) {
            error = finalQuality.message.empty()
                ? "BLOCKED: re-rendered candidate failed the automatic quality gate"
                : "BLOCKED: re-rendered candidate failed automatic quality verification: " +
                    finalQuality.message;
            return false;
        }
        output = std::move(candidate);
        return true;
    } catch (const std::exception& exception) {
        error = std::string("recommended candidate render failed: ") + exception.what();
        return false;
    } catch (...) {
        error = "recommended candidate render failed with an unknown error";
        return false;
    }
}

} // namespace ventu
