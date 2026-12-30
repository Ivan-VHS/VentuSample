#pragma once

#include "sample_quality.hpp"
#include "stereo_phase.hpp"

#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace ventu {

enum class AxiomProfileKind {
    OneShot,
    Loop,
    BeatMaster,
    SpotifyStreamingMaster,
    Custom
};

struct AxiomProfile {
    std::string id{"axiom.custom.v1"};
    SampleQualityProfile sampleQuality{};

    // The true-peak value is measured by VentuSample's windowed-sinc estimator.
    // This is an explicit delivery ceiling, not a claim of third-party certification.
    double truePeakCeilingDbtp{0.0};

    // LUFS is optional for short assets. It becomes a release condition only
    // when a delivery profile explicitly supplies a target and requires it.
    std::optional<double> targetIntegratedLufs;
    double loudnessToleranceDb{1.5};
    bool requireIntegratedLufs{false};

    // Crest factor is reported separately from the EBU/ITU loudness result.
    // No genre-independent minimum is imposed unless the profile supplies one.
    std::optional<double> minimumCrestDb;

    // Phase is judged through negative-correlation windows and mono fold-down
    // loss, not by demanding a high positive L/R correlation.
    double antiPhaseThreshold{-0.25};
    double minimumMonoFoldDownRmsRatio{0.25};
    std::size_t phaseWindowFrames{2048u};

    // Spectral limits are opt-in and profile-specific. Ratios are ordered:
    // sub, low, mid, upper-mid, air.
    bool enforceSpectralLimits{false};
    std::array<double, 5> minimumBandEnergyRatio{};
    std::array<double, 5> maximumBandEnergyRatio{1.0, 1.0, 1.0, 1.0, 1.0};
};

struct AxiomFinding {
    std::string code;
    SampleQualitySeverity severity{SampleQualitySeverity::Info};
    std::string dimension;
    std::string message;
    std::string recommendation;
};

struct AxiomVerificationReport {
    bool valid{false};
    bool compliant{false};
    std::string profileId;
    std::string measurementBasis;
    std::string message;

    bool truePeakAvailable{false};
    double truePeakDbtp{-240.0};
    double truePeakCeilingDbtp{0.0};
    std::optional<double> integratedLufs;
    std::optional<double> targetIntegratedLufs;
    double loudnessToleranceDb{1.5};
    std::optional<double> phaseMinimumCorrelation;
    std::optional<double> phaseMeanCorrelation;
    std::optional<double> phaseMaximumCorrelation;
    bool stereoPhaseApplicable{false};

    SampleQualityReport signal;
    StereoPhaseReport phase;
    std::vector<AxiomFinding> findings;
};

AxiomProfile makeAxiomProfile(AxiomProfileKind kind);

class AxiomVerifier {
public:
    AxiomVerificationReport adjudicate(
        const AudioBuffer& audio,
        const AxiomProfile& profile
    ) const;
};

std::string serializeAxiomReport(const AxiomVerificationReport& report);
const char* toString(AxiomProfileKind kind) noexcept;

} // namespace ventu
