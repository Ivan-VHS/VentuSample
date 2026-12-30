#include "axiom_verifier.hpp"

#include "audio_loudness.hpp"
#include "mastering.hpp"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <utility>

namespace ventu {
namespace {

void addFinding(AxiomVerificationReport& report,
                const char* code,
                SampleQualitySeverity severity,
                const char* dimension,
                std::string message,
                std::string recommendation) {
    report.findings.push_back({
        code, severity, dimension, std::move(message), std::move(recommendation)
    });
}

std::string escapeJson(const std::string& value) {
    std::string result;
    result.reserve(value.size() + 8u);
    for (const unsigned char character : value) {
        switch (character) {
        case '"': result += "\\\""; break;
        case '\\': result += "\\\\"; break;
        case '\b': result += "\\b"; break;
        case '\f': result += "\\f"; break;
        case '\n': result += "\\n"; break;
        case '\r': result += "\\r"; break;
        case '\t': result += "\\t"; break;
        default:
            if (character < 0x20u) {
                constexpr char hex[] = "0123456789abcdef";
                result += "\\u00";
                result += hex[(character >> 4u) & 0x0Fu];
                result += hex[character & 0x0Fu];
            } else {
                result += static_cast<char>(character);
            }
            break;
        }
    }
    return result;
}

bool validateProfile(const AxiomProfile& profile, std::string& error) {
    error.clear();
    if (profile.id.empty() || profile.id.size() > 128u) {
        error = "Axiom profile id must contain between 1 and 128 characters.";
        return false;
    }
    if (!std::isfinite(profile.truePeakCeilingDbtp) ||
        profile.truePeakCeilingDbtp < -24.0 || profile.truePeakCeilingDbtp > 0.0) {
        error = "true-peak ceiling must be finite and within [-24, 0] dBTP.";
        return false;
    }
    if (!std::isfinite(profile.loudnessToleranceDb) ||
        profile.loudnessToleranceDb < 0.0 || profile.loudnessToleranceDb > 24.0) {
        error = "loudness tolerance must be finite and within [0, 24] LU.";
        return false;
    }
    if (profile.targetIntegratedLufs.has_value() &&
        (!std::isfinite(*profile.targetIntegratedLufs) ||
         *profile.targetIntegratedLufs < -70.0 || *profile.targetIntegratedLufs > 0.0)) {
        error = "target integrated loudness must be finite and within [-70, 0] LUFS.";
        return false;
    }
    if (profile.requireIntegratedLufs && !profile.targetIntegratedLufs.has_value()) {
        error = "a required integrated-loudness check needs an explicit target.";
        return false;
    }
    if (profile.minimumCrestDb.has_value() &&
        (!std::isfinite(*profile.minimumCrestDb) ||
         *profile.minimumCrestDb < 0.0 || *profile.minimumCrestDb > 60.0)) {
        error = "minimum crest factor must be finite and within [0, 60] dB.";
        return false;
    }
    if (!std::isfinite(profile.antiPhaseThreshold) ||
        profile.antiPhaseThreshold < -1.0 || profile.antiPhaseThreshold >= 0.0) {
        error = "anti-phase threshold must be finite and within [-1, 0).";
        return false;
    }
    if (!std::isfinite(profile.minimumMonoFoldDownRmsRatio) ||
        profile.minimumMonoFoldDownRmsRatio < 0.0 ||
        profile.minimumMonoFoldDownRmsRatio > 1.0) {
        error = "minimum mono fold-down RMS ratio must be within [0, 1].";
        return false;
    }
    if (profile.phaseWindowFrames == 0u || profile.phaseWindowFrames > 1'000'000u) {
        error = "phase window must be within 1..1000000 frames.";
        return false;
    }

    if (profile.enforceSpectralLimits) {
        for (std::size_t band = 0u; band < profile.minimumBandEnergyRatio.size(); ++band) {
            const double minimum = profile.minimumBandEnergyRatio[band];
            const double maximum = profile.maximumBandEnergyRatio[band];
            if (!std::isfinite(minimum) || !std::isfinite(maximum) ||
                minimum < 0.0 || maximum > 1.0 || minimum > maximum) {
                error = "spectral band limits must be finite, ordered, and within [0, 1].";
                return false;
            }
        }
    }

    SampleQualityProfile quality = profile.sampleQuality;
    // Axiom owns the authoritative true-peak and phase decisions below. Disable
    // the older coarse estimates in the nested sample-quality pass to avoid
    // contradictory duplicate findings.
    quality.truePeakCeilingDbtp = 0.0;
    quality.monoCorrelationFloor = -1.0;
    quality.targetIntegratedLufs.reset();
    SampleQualityOptions options;
    return validateSampleQualitySettings(quality, options, error);
}

void appendNumber(std::ostringstream& stream, double value) {
    if (std::isfinite(value)) stream << value;
    else stream << "null";
}

} // namespace

const char* toString(AxiomProfileKind kind) noexcept {
    switch (kind) {
    case AxiomProfileKind::OneShot: return "OneShot";
    case AxiomProfileKind::Loop: return "Loop";
    case AxiomProfileKind::BeatMaster: return "BeatMaster";
    case AxiomProfileKind::SpotifyStreamingMaster: return "SpotifyStreamingMaster";
    case AxiomProfileKind::Custom: return "Custom";
    }
    return "Custom";
}

AxiomProfile makeAxiomProfile(AxiomProfileKind kind) {
    AxiomProfile profile;
    profile.sampleQuality.truePeakCeilingDbtp = 0.0;
    profile.sampleQuality.monoCorrelationFloor = -1.0;
    profile.sampleQuality.targetIntegratedLufs.reset();

    switch (kind) {
    case AxiomProfileKind::OneShot:
        profile.id = "axiom.oneshot.v1";
        profile.sampleQuality.minimumDurationSeconds = 0.01;
        profile.sampleQuality.maximumDurationSeconds = 30.0;
        profile.truePeakCeilingDbtp = 0.0;
        profile.requireIntegratedLufs = false;
        break;
    case AxiomProfileKind::Loop:
        profile.id = "axiom.loop.v1";
        profile.sampleQuality.minimumDurationSeconds = 0.05;
        profile.sampleQuality.maximumDurationSeconds = 120.0;
        profile.truePeakCeilingDbtp = 0.0;
        profile.requireIntegratedLufs = false;
        break;
    case AxiomProfileKind::BeatMaster:
        profile.id = "axiom.beat-master.v1";
        profile.sampleQuality.minimumDurationSeconds = 0.25;
        profile.sampleQuality.maximumDurationSeconds = 600.0;
        profile.truePeakCeilingDbtp = -1.0;
        profile.requireIntegratedLufs = false;
        break;
    case AxiomProfileKind::SpotifyStreamingMaster:
        profile.id = "axiom.spotify-streaming-master.v1";
        profile.sampleQuality.minimumDurationSeconds = 1.0;
        profile.sampleQuality.maximumDurationSeconds = 600.0;
        profile.targetIntegratedLufs = -14.0;
        profile.loudnessToleranceDb = 1.5;
        profile.requireIntegratedLufs = true;
        profile.truePeakCeilingDbtp = -1.0;
        break;
    case AxiomProfileKind::Custom:
        profile.id = "axiom.custom.v1";
        break;
    }
    return profile;
}

AxiomVerificationReport AxiomVerifier::adjudicate(
    const AudioBuffer& audio,
    const AxiomProfile& profile
) const {
    AxiomVerificationReport report;
    report.profileId = profile.id;
    report.truePeakCeilingDbtp = profile.truePeakCeilingDbtp;
    report.targetIntegratedLufs = profile.targetIntegratedLufs;
    report.loudnessToleranceDb = profile.loudnessToleranceDb;
    report.measurementBasis =
        "ITU-R BS.1770-6 Annex 1 loudness measurement; VentuSample windowed-sinc true-peak estimate; "
        "windowed stereo correlation and measured mono fold-down; FFT band-energy profile.";

    std::string profileError;
    if (!validateProfile(profile, profileError)) {
        report.message = profileError;
        addFinding(report, "axiom.profile.invalid", SampleQualitySeverity::Error,
                   "configuration", profileError,
                   "Correct the Axiom profile before running the release gate.");
        return report;
    }

    SampleQualityProfile qualityProfile = profile.sampleQuality;
    qualityProfile.truePeakCeilingDbtp = 0.0;
    qualityProfile.monoCorrelationFloor = -1.0;
    qualityProfile.targetIntegratedLufs.reset();

    report.signal = analyzeSampleQuality(audio, qualityProfile);
    if (!report.signal.valid) {
        report.message = report.signal.message.empty()
            ? "Axiom could not validate the input audio structure."
            : report.signal.message;
        addFinding(report, "axiom.audio.invalid", SampleQualitySeverity::Error,
                   "structure", report.message,
                   "Check sample rate, channel layout, frame boundaries, and finite sample values.");
        return report;
    }
    report.valid = true;

    const double truePeakLinear = estimateTruePeak(audio, 8u);
    if (std::isfinite(truePeakLinear) && truePeakLinear >= 0.0) {
        report.truePeakAvailable = true;
        report.truePeakDbtp = truePeakLinear > 1.0e-12
            ? 20.0 * std::log10(truePeakLinear) : -240.0;
        if (report.truePeakDbtp > profile.truePeakCeilingDbtp + 0.01) {
            std::ostringstream message;
            message << std::fixed << std::setprecision(2)
                    << "True peak " << report.truePeakDbtp
                    << " dBTP exceeds the profile ceiling of "
                    << profile.truePeakCeilingDbtp << " dBTP.";
            addFinding(report, "axiom.true_peak.exceeded", SampleQualitySeverity::Error,
                       "true_peak", message.str(),
                       "Apply a true-peak limiter or reduce gain, then export and verify the saved file again.");
        }
    } else {
        addFinding(report, "axiom.true_peak.unavailable", SampleQualitySeverity::Error,
                   "true_peak", "The true-peak estimator rejected the audio buffer.",
                   "Check the buffer format and supported sample-rate range.");
    }

    const LoudnessAnalysis loudness = analyzeIntegratedLoudness(audio);
    if (loudness.valid && loudness.integratedLufs.has_value()) {
        report.integratedLufs = loudness.integratedLufs;
        if (profile.targetIntegratedLufs.has_value()) {
            const double deviation = std::abs(
                *report.integratedLufs - *profile.targetIntegratedLufs);
            if (deviation > profile.loudnessToleranceDb + 1.0e-9) {
                std::ostringstream message;
                message << std::fixed << std::setprecision(2)
                        << "Integrated loudness " << *report.integratedLufs
                        << " LUFS differs from the profile target "
                        << *profile.targetIntegratedLufs << " LUFS by "
                        << deviation << " LU.";
                addFinding(report, "axiom.loudness.out_of_profile", SampleQualitySeverity::Error,
                           "loudness", message.str(),
                           "Use the selected delivery profile and re-measure after all gain and encoding stages.");
            }
        }
    } else if (profile.requireIntegratedLufs) {
        addFinding(report, "axiom.loudness.required_but_unavailable",
                   SampleQualitySeverity::Error, "loudness",
                   "Integrated loudness is required by this profile but no valid gated measurement is available.",
                   "Use a sufficiently long programme signal above the measurement gates; do not substitute RMS for LUFS.");
    } else {
        addFinding(report, "axiom.loudness.not_applicable",
                   SampleQualitySeverity::Info, "loudness",
                   "Integrated LUFS is unavailable or not required for this asset profile.",
                   "For short one-shots, use peak, transient, spectrum, and mono-compatibility measurements instead.");
    }

    if (profile.minimumCrestDb.has_value() &&
        report.signal.crestDb + 1.0e-9 < *profile.minimumCrestDb) {
        std::ostringstream message;
        message << std::fixed << std::setprecision(2)
                << "Crest factor " << report.signal.crestDb
                << " dB is below the profile minimum of "
                << *profile.minimumCrestDb << " dB.";
        addFinding(report, "axiom.dynamics.crest_below_minimum", SampleQualitySeverity::Error,
                   "dynamics", message.str(),
                   "Inspect transient shaping and compression; the threshold is profile-specific, not a universal DR standard.");
    }

    if (audio.channels >= 2) {
        report.phase = analyzeStereoPhase(
            audio, profile.phaseWindowFrames, profile.antiPhaseThreshold);
        if (report.phase.valid && report.phase.windowsAnalyzed > 0u) {
            report.stereoPhaseApplicable = true;
            report.phaseMinimumCorrelation = report.phase.minCorrelation;
            report.phaseMeanCorrelation = report.phase.meanCorrelation;
            report.phaseMaximumCorrelation = report.phase.maxCorrelation;
            if (report.phase.phaseRisk) {
                const bool severeMonoLoss = report.signal.monoFoldDownAvailable &&
                    report.signal.monoFoldDownRmsRatio <
                        profile.minimumMonoFoldDownRmsRatio;
                addFinding(report, "axiom.phase.anti_phase_window",
                           severeMonoLoss ? SampleQualitySeverity::Error
                                          : SampleQualitySeverity::Warning,
                           "phase",
                           severeMonoLoss
                               ? "Anti-phase content causes substantial mono fold-down energy loss."
                               : "At least one analysis window contains negative stereo correlation.",
                           "Inspect polarity, stereo width, and side-channel processing; compare the saved file in mono.");
            }
        } else if (!report.phase.valid) {
            addFinding(report, "axiom.phase.analysis_unavailable",
                       SampleQualitySeverity::Warning, "phase",
                       report.phase.message.empty()
                           ? "Stereo phase analysis was unavailable."
                           : report.phase.message,
                       "Check that the first two channels contain measurable signal.");
        }
    } else {
        addFinding(report, "axiom.phase.not_applicable",
                   SampleQualitySeverity::Info, "phase",
                   "Stereo phase is not applicable to a mono asset.",
                   "A mono asset is not assigned a fabricated perfect-correlation score.");
    }

    if (profile.enforceSpectralLimits) {
        if (!report.signal.spectrum.valid) {
            addFinding(report, "axiom.spectrum.required_but_unavailable",
                       SampleQualitySeverity::Error, "spectrum",
                       "The selected profile requires spectral limits, but no valid spectrum was produced.",
                       "Provide a sufficiently long non-silent signal or disable the spectral gate for this asset type.");
        } else {
            for (std::size_t band = 0u; band < profile.minimumBandEnergyRatio.size(); ++band) {
                const double value = report.signal.spectrum.bandEnergyRatio[band];
                if (value < profile.minimumBandEnergyRatio[band] - 1.0e-9 ||
                    value > profile.maximumBandEnergyRatio[band] + 1.0e-9) {
                    static constexpr const char* bandNames[] = {
                        "sub", "low", "mid", "upper-mid", "air"
                    };
                    std::ostringstream message;
                    message << std::fixed << std::setprecision(4)
                            << bandNames[band] << " band energy ratio " << value
                            << " is outside the configured range ["
                            << profile.minimumBandEnergyRatio[band] << ", "
                            << profile.maximumBandEnergyRatio[band] << "].";
                    addFinding(report, "axiom.spectrum.band_out_of_profile",
                               SampleQualitySeverity::Warning, "spectrum",
                               message.str(),
                               "Review the spectrum against the intended instrument and genre profile; do not flatten the mix to a generic curve.");
                }
            }
        }
    }

    for (const auto& issue : report.signal.issues) {
        report.findings.push_back({
            issue.code, issue.severity, issue.dimension, issue.message, issue.recommendation
        });
    }
    if (!report.signal.passed) {
        addFinding(report, "axiom.signal_quality.rejected",
                   SampleQualitySeverity::Error, "signal_quality",
                   "The underlying sample-quality gate did not reach its configured passing score.",
                   "Resolve the reported structural, clipping, DC-offset, duration, or signal-level findings and rerun Axiom.");
    }

    const bool hasError = std::any_of(
        report.findings.begin(), report.findings.end(),
        [](const AxiomFinding& finding) {
            return finding.severity == SampleQualitySeverity::Error;
        });
    report.compliant = !hasError;
    report.message = report.compliant
        ? "Axiom release gate passed."
        : "Axiom release gate rejected the audio.";
    return report;
}

std::string serializeAxiomReport(const AxiomVerificationReport& report) {
    std::ostringstream stream;
    stream << std::setprecision(10)
           << "{\"schema\":\"ventusample.axiom-verifier.v1\""
           << ",\"profile\":\"" << escapeJson(report.profileId) << "\""
           << ",\"valid\":" << (report.valid ? "true" : "false")
           << ",\"compliant\":" << (report.compliant ? "true" : "false")
           << ",\"measurement_basis\":\"" << escapeJson(report.measurementBasis) << "\""
           << ",\"true_peak_dbtp\":";
    if (report.truePeakAvailable) appendNumber(stream, report.truePeakDbtp);
    else stream << "null";

    stream << ",\"true_peak_ceiling_dbtp\":";
    appendNumber(stream, report.truePeakCeilingDbtp);

    stream << ",\"integrated_lufs\":";
    if (report.integratedLufs.has_value()) appendNumber(stream, *report.integratedLufs);
    else stream << "null";
    stream << ",\"target_integrated_lufs\":";
    if (report.targetIntegratedLufs.has_value()) appendNumber(stream, *report.targetIntegratedLufs);
    else stream << "null";
    stream << ",\"loudness_tolerance_lu\":";
    appendNumber(stream, report.loudnessToleranceDb);

    stream << ",\"dynamic_range\":{\"crest_db\":";
    if (report.signal.valid) appendNumber(stream, report.signal.crestDb);
    else stream << "null";
    stream << ",\"attack_to_body_ratio\":";
    if (report.signal.valid) appendNumber(stream, report.signal.attackToBodyRatio);
    else stream << "null";
    stream << ",\"clipping_ratio\":";
    if (report.signal.valid) appendNumber(stream, report.signal.clippingRatio);
    else stream << "null";
    stream << "}";

    stream << ",\"phase\":{\"applicable\":"
           << (report.stereoPhaseApplicable ? "true" : "false")
           << ",\"minimum_correlation\":";
    if (report.phaseMinimumCorrelation.has_value()) appendNumber(stream, *report.phaseMinimumCorrelation);
    else stream << "null";
    stream << ",\"mean_correlation\":";
    if (report.phaseMeanCorrelation.has_value()) appendNumber(stream, *report.phaseMeanCorrelation);
    else stream << "null";
    stream << ",\"maximum_correlation\":";
    if (report.phaseMaximumCorrelation.has_value()) appendNumber(stream, *report.phaseMaximumCorrelation);
    else stream << "null";
    stream << ",\"anti_phase_windows\":" << report.phase.antiPhaseWindows << "}";

    stream << ",\"spectrum\":{\"valid\":"
           << (report.signal.spectrum.valid ? "true" : "false")
           << ",\"centroid_hz\":";
    appendNumber(stream, report.signal.spectrum.centroidHz);
    stream << ",\"flatness\":";
    appendNumber(stream, report.signal.spectrum.flatness);
    stream << ",\"band_energy_ratio\":[";
    for (std::size_t band = 0u; band < report.signal.spectrum.bandEnergyRatio.size(); ++band) {
        if (band != 0u) stream << ',';
        appendNumber(stream, report.signal.spectrum.bandEnergyRatio[band]);
    }
    stream << "]}";

    stream << ",\"findings\":[";
    for (std::size_t index = 0u; index < report.findings.size(); ++index) {
        if (index != 0u) stream << ',';
        const auto& finding = report.findings[index];
        stream << "{\"code\":\"" << escapeJson(finding.code)
               << "\",\"severity\":\"" << toString(finding.severity)
               << "\",\"dimension\":\"" << escapeJson(finding.dimension)
               << "\",\"message\":\"" << escapeJson(finding.message)
               << "\",\"recommendation\":\"" << escapeJson(finding.recommendation)
               << "\"}";
    }
    stream << "],\"message\":\"" << escapeJson(report.message) << "\"}";
    return stream.str();
}

} // namespace ventu
