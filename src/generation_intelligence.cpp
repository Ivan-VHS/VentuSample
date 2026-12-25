#include "generation_intelligence.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <utility>

namespace ventu {
namespace {

struct CandidateProfile {
    const char* name;
    int densityDelta;
    int gritDelta;
    int saturationDelta;
    int stereoDelta;
};

constexpr std::array<CandidateProfile, 4> kCandidateProfiles{{
    {"current settings", 0, 0, 0, 0},
    {"clean headroom", -4, -8, -12, -6},
    {"transient impact", 8, 2, 4, 0},
    {"phase-safe width", 0, -2, -4, -14},
}};

int boundedPercent(int value) noexcept {
    return std::clamp(value, 0, 100);
}

bool betterCandidate(const GenerationCandidateReport& candidate,
                     const GenerationCandidateReport& current) noexcept {
    if (candidate.qualityGatePassed != current.qualityGatePassed)
        return candidate.qualityGatePassed;
    if (candidate.technicalScore != current.technicalScore)
        return candidate.technicalScore > current.technicalScore;
    if (candidate.cadenceAnalyzed != current.cadenceAnalyzed)
        return candidate.cadenceAnalyzed;
    if (candidate.cadenceAnalyzed &&
        candidate.cadenceAccuracyPercent != current.cadenceAccuracyPercent)
        return candidate.cadenceAccuracyPercent > current.cadenceAccuracyPercent;
    return candidate.ordinal < current.ordinal;
}

void appendQualityGuidance(GenerationIntelligenceReport& report) {
    for (const auto& issue : report.quality.issues) {
        if (issue.severity == SampleQualitySeverity::Info ||
            issue.recommendation.empty()) continue;
        if (std::find(report.recommendations.begin(), report.recommendations.end(),
                      issue.recommendation) == report.recommendations.end()) {
            report.recommendations.push_back(issue.recommendation);
        }
    }
}

} // namespace

GenerationIntelligenceReport optimizeGeneration(
    const Parameters& parameters,
    const GenerationIntelligenceOptions& options,
    const AudioBuffer* sourceSample
) {
    GenerationIntelligenceReport report;
    report.recommendedParameters = parameters;

    if (options.candidateBudget < 1u || options.candidateBudget > 8u) {
        report.message = "Candidate budget must be between 1 and 8.";
        return report;
    }
    if (options.minimumTechnicalScore < 1u || options.minimumTechnicalScore > 100u) {
        report.message = "Minimum technical score must be between 1 and 100.";
        return report;
    }
    if (const auto validation = validate(parameters); !validation.empty()) {
        report.message = "Generation settings are invalid: " + validation;
        return report;
    }
    if (parameters.target == Target::OneShotKit) {
        report.message =
            "The current optimizer scores one rendered loop or layer at a time; "
            "a multi-file one-shot kit needs a kit-level aggregate report.";
        return report;
    }
    SampleQualityProfile qualityProfile;
    qualityProfile.passingScore = options.minimumTechnicalScore;
    const SampleQualityOptions analysisOptions{654u, 2u};

    if (sourceSample != nullptr) {
        if (sourceSample->sampleRate != parameters.sampleRate) {
            report.message =
                "Source sample rate must match the generation rate; resampling is not implicit.";
            return report;
        }
        const auto sourceQuality = analyzeSampleQuality(*sourceSample, qualityProfile, analysisOptions);
        if (!sourceQuality.valid) {
            report.message = "Source sample cannot be analyzed: " + sourceQuality.message;
            return report;
        }
    }

    report.candidates.reserve(options.candidateBudget);
    bool hasCandidate = false;
    std::size_t bestIndex = 0u;

    for (unsigned index = 0u; index < options.candidateBudget; ++index) {
        const auto& profile = kCandidateProfiles[index % kCandidateProfiles.size()];
        Parameters candidateParameters = parameters;
        candidateParameters.densityPercent =
            boundedPercent(candidateParameters.densityPercent + profile.densityDelta);
        candidateParameters.gritPercent =
            boundedPercent(candidateParameters.gritPercent + profile.gritDelta);
        candidateParameters.saturationPercent =
            boundedPercent(candidateParameters.saturationPercent + profile.saturationDelta);
        candidateParameters.stereoPercent =
            boundedPercent(candidateParameters.stereoPercent + profile.stereoDelta);

        GenerationCandidateReport candidate;
        candidate.ordinal = index + 1u;
        candidate.profile = profile.name;
        candidate.densityPercent = candidateParameters.densityPercent;
        candidate.gritPercent = candidateParameters.gritPercent;
        candidate.saturationPercent = candidateParameters.saturationPercent;
        candidate.stereoPercent = candidateParameters.stereoPercent;

        if (const auto validation = validate(candidateParameters); !validation.empty()) {
            candidate.error = validation;
            report.candidates.push_back(std::move(candidate));
            continue;
        }

        const auto audio = render(candidateParameters, static_cast<int>(index), {}, sourceSample);
        if (audio.samples.empty()) {
            candidate.error = "Renderer returned an empty audio buffer.";
            report.candidates.push_back(std::move(candidate));
            continue;
        }

        auto quality = analyzeSampleQuality(audio, qualityProfile, analysisOptions);
        if (!quality.valid) {
            candidate.error = quality.message.empty()
                ? "Rendered audio did not pass structural analysis."
                : quality.message;
            report.candidates.push_back(std::move(candidate));
            continue;
        }

        auto cadence = analyzeCadence(audio, candidateParameters.bpm,
                                      candidateParameters.swingPercent);
        candidate.technicalScore = quality.technicalScore;
        candidate.qualityGatePassed = quality.passed &&
            quality.technicalScore >= options.minimumTechnicalScore;
        candidate.cadenceAnalyzed = cadence.valid && cadence.analyzed;
        candidate.cadenceAccuracyPercent = candidate.cadenceAnalyzed
            ? cadence.gridAccuracyPercent : 0.0;
        candidate.truePeakDbtp = quality.truePeakDbtp;

        report.candidates.push_back(candidate);
        const std::size_t candidateIndex = report.candidates.size() - 1u;
        if (!hasCandidate ||
            betterCandidate(report.candidates[candidateIndex],
                            report.candidates[bestIndex])) {
            hasCandidate = true;
            bestIndex = candidateIndex;
            report.quality = std::move(quality);
            report.cadence = std::move(cadence);
            report.recommendedParameters = std::move(candidateParameters);
        }
    }

    if (!hasCandidate) {
        report.message = "No candidate could be rendered and analyzed.";
        report.recommendations.emplace_back(
            "Check the selected instrument, source sample and generation settings.");
        return report;
    }

    report.valid = true;
    report.selectedCandidate = bestIndex;
    report.qualityGatePassed = report.candidates[bestIndex].qualityGatePassed;
    appendQualityGuidance(report);

    if (!report.qualityGatePassed) {
        report.message =
            "The best candidate did not meet the technical quality gate. "
            "No export was started; review the diagnostics before publishing.";
        if (report.recommendations.empty()) {
            report.recommendations.emplace_back(
                "Adjust the source or processing settings, then run the local comparison again.");
        }
    } else {
        report.message =
            "Local candidate comparison completed. The recommended settings are ready "
            "for review; export remains an explicit user action.";
    }

    if (report.cadence.valid && !report.cadence.analyzed) {
        report.recommendations.emplace_back(
            "This target produced no scheduled note events; rhythm-grid accuracy is informational.");
    } else if (report.cadence.analyzed &&
               report.cadence.gridAccuracyPercent < 95.0) {
        report.recommendations.emplace_back(
            "Review off-grid note events and swing settings before treating the rhythm as final.");
    }

    return report;
}

} // namespace ventu
