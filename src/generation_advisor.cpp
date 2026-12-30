#include "generation_advisor.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace ventu {
namespace {

double clampEvidence(double value) noexcept {
    if (!std::isfinite(value)) return 0.0;
    return std::clamp(value, 0.0, 1.0);
}

unsigned reductionFor(double severity, unsigned minimum, unsigned maximum) noexcept {
    if (!std::isfinite(severity)) return minimum;
    const double bounded = std::clamp(severity, 0.0, 1.0);
    const double span = static_cast<double>(maximum - minimum);
    return minimum + static_cast<unsigned>(std::lround(bounded * span));
}

void addAdvisory(GenerationAdvisorReport& report,
                 const GenerationAdvisorOptions& options,
                 std::string code,
                 GenerationAdviceKind kind,
                 std::string rationale,
                 double evidenceStrength,
                 std::vector<GenerationParameterChange> changes = {}) {
    if (report.recommendations.size() >= options.maximumRecommendations) return;
    report.recommendations.push_back({
        std::move(code),
        kind,
        std::move(rationale),
        clampEvidence(evidenceStrength),
        std::move(changes)
    });
}

} // namespace

bool GenerationAdvisorReport::hasParameterChanges() const noexcept {
    return std::any_of(recommendations.begin(), recommendations.end(),
        [](const GenerationAdvice& advice) { return !advice.changes.empty(); });
}

GenerationAdvisorReport adviseGeneration(
    const AudioBuffer& renderedAudio,
    const Parameters& requestedParameters,
    const GenerationAdvisorOptions& options) {
    GenerationAdvisorReport report;
    report.proposedParameters = requestedParameters;

    if (options.maximumRecommendations == 0u ||
        options.maximumRecommendations > 8u) {
        report.error = "maximumRecommendations must be between 1 and 8";
        return report;
    }

    const std::string parameterError = validate(requestedParameters);
    if (!parameterError.empty()) {
        report.error = "generation parameters are invalid: " + parameterError;
        return report;
    }

    report.quality = analyzeSampleQuality(renderedAudio, options.qualityProfile);
    if (!report.quality.valid) {
        report.error = report.quality.message.empty()
            ? "rendered audio failed the signal-quality preflight"
            : report.quality.message;
        return report;
    }

    report.valid = true;

    // Drive reduction is suggested only when the measured render actually
    // clips. The advisor never raises gain to compensate for a weak signal.
    if (report.quality.clippingRatio > 0.0) {
        std::vector<GenerationParameterChange> changes;
        const double severity = std::clamp(report.quality.clippingRatio * 100.0, 0.0, 1.0);
        const unsigned driveReduction = reductionFor(severity, 5u, 15u);

        if (report.proposedParameters.saturationPercent > 0) {
            const int before = report.proposedParameters.saturationPercent;
            report.proposedParameters.saturationPercent =
                std::max(0, before - static_cast<int>(driveReduction));
            if (before != report.proposedParameters.saturationPercent) {
                changes.push_back({"saturationPercent", before,
                                   report.proposedParameters.saturationPercent});
            }
        }

        if (report.proposedParameters.gritPercent > 0) {
            const int before = report.proposedParameters.gritPercent;
            report.proposedParameters.gritPercent = std::max(0, before - 5);
            if (before != report.proposedParameters.gritPercent) {
                changes.push_back({"gritPercent", before,
                                   report.proposedParameters.gritPercent});
            }
        }

        addAdvisory(report, options, "generation.reduce-drive-after-clipping",
            GenerationAdviceKind::ParameterAdjustment,
            "The rendered signal contains clipped samples. Reduce generated drive first; "
            "do not try to repair clipped peaks by turning the master louder.",
            1.0 - std::exp(-report.quality.clippingRatio * 1000.0),
            std::move(changes));
    }

    const bool weakMonoFoldDown =
        report.quality.monoFoldDownAvailable &&
        report.quality.monoFoldDownRmsRatio < 0.55;
    const bool adverseCorrelation =
        report.quality.stereoCorrelationValid &&
        report.quality.stereoCorrelation < options.qualityProfile.monoCorrelationFloor;

    if ((weakMonoFoldDown || adverseCorrelation) &&
        report.proposedParameters.stereoPercent > 20) {
        const int before = report.proposedParameters.stereoPercent;
        const int reduction = weakMonoFoldDown &&
            report.quality.monoFoldDownRmsRatio < 0.25 ? 20 : 12;
        report.proposedParameters.stereoPercent = std::max(20, before - reduction);

        addAdvisory(report, options, "generation.restore-mono-compatibility",
            GenerationAdviceKind::StereoCompatibility,
            "Stereo analysis shows phase risk in mono fold-down. Narrow the generated "
            "stereo field and re-check the rendered result before export.",
            weakMonoFoldDown
                ? clampEvidence((0.55 - report.quality.monoFoldDownRmsRatio) / 0.55)
                : clampEvidence((options.qualityProfile.monoCorrelationFloor -
                                report.quality.stereoCorrelation) / 1.25),
            {{"stereoPercent", before, report.proposedParameters.stereoPercent}});
    }

    if (report.quality.truePeakDbtp >
        options.qualityProfile.truePeakCeilingDbtp + 0.05) {
        addAdvisory(report, options, "generation.true-peak-protection",
            GenerationAdviceKind::TruePeakProtection,
            "Measured true peak is above the selected ceiling. Use the true-peak-aware "
            "master/export stage and re-measure the final encoded file; sample-peak "
            "normalization alone is not a true-peak guarantee.",
            clampEvidence((report.quality.truePeakDbtp -
                           options.qualityProfile.truePeakCeilingDbtp) / 3.0));
    }

    if (std::abs(report.quality.dcOffset) >
        options.qualityProfile.maximumDcOffset) {
        addAdvisory(report, options, "generation.remove-dc-offset",
            GenerationAdviceKind::DcOffsetCorrection,
            "A channel DC offset exceeds the selected tolerance. Apply the existing "
            "offline DC-correction/completion stage before final export.",
            clampEvidence(std::abs(report.quality.dcOffset) /
                          std::max(options.qualityProfile.maximumDcOffset, 1.0e-9)));
    }

    if (report.quality.spectrum.valid) {
        const double lowBand =
            report.quality.spectrum.bandEnergyRatio[0] +
            report.quality.spectrum.bandEnergyRatio[1];
        if (lowBand < 0.08) {
            addAdvisory(report, options, "generation.review-low-end-foundation",
                GenerationAdviceKind::LowEndReview,
                "Sub/low-band energy is modest in this analysis window. Review the kick "
                "and bass arrangement against a level-matched reference; avoid a blind "
                "low-shelf boost that could consume headroom.",
                clampEvidence((0.08 - lowBand) / 0.08));
        }
    }

    if (options.qualityProfile.targetIntegratedLufs.has_value() &&
        report.quality.integratedLufs.has_value() &&
        std::abs(*report.quality.integratedLufs -
                 *options.qualityProfile.targetIntegratedLufs) >
            options.qualityProfile.loudnessToleranceDb) {
        addAdvisory(report, options, "generation.review-mastering-loudness",
            GenerationAdviceKind::LoudnessReview,
            "Integrated loudness is outside the requested profile tolerance. Treat this "
            "as a mastering-stage decision and preserve the true-peak ceiling.",
            clampEvidence(std::abs(*report.quality.integratedLufs -
                                   *options.qualityProfile.targetIntegratedLufs) /
                          std::max(options.qualityProfile.loudnessToleranceDb, 0.1)));
    }

    return report;
}

const char* toString(GenerationAdviceKind kind) noexcept {
    switch (kind) {
    case GenerationAdviceKind::ParameterAdjustment: return "parameter_adjustment";
    case GenerationAdviceKind::TruePeakProtection: return "true_peak_protection";
    case GenerationAdviceKind::DcOffsetCorrection: return "dc_offset_correction";
    case GenerationAdviceKind::StereoCompatibility: return "stereo_compatibility";
    case GenerationAdviceKind::LowEndReview: return "low_end_review";
    case GenerationAdviceKind::LoudnessReview: return "loudness_review";
    }
    return "unknown";
}

} // namespace ventu
