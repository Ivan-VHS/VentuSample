#pragma once

#include "generator.hpp"
#include "sample_quality.hpp"

#include <string>
#include <vector>

namespace ventu {

enum class CompositionBlockKind {
    Intro,
    Theme,
    Build,
    Hook,
    Break,
    Return,
    Outro
};

struct CompositionBlock {
    CompositionBlockKind kind{CompositionBlockKind::Theme};
    int firstBar{0};
    int barCount{0};
    int energyPercent{70};
    std::string label;
};

struct CompositionReworkOptions {
    Style style{Style::EastCoast};
    Scale scale{Scale::NaturalMinor};
    Sampler sampler{Sampler::MPC3000XL};
    Timbre timbre{Timbre::Keys};
    int bpm{93};
    int bars{48};
    int sampleRate{44100};
    WavSampleFormat exportSampleFormat{WavSampleFormat::Pcm24};
    int rootNote{0};
    int swingPercent{58};
    int energyPercent{72};
    int densityPercent{72};
    int gritPercent{22};
    int saturationPercent{24};
    int stereoPercent{72};
    int highPassHz{32};
    int lowPassHz{18000};
    int snareOffsetMs{15};
    double busCompressionRatio{4.0};
    std::string proceduralInstrumentPath;
    int sourceBlendPercent{48};
    int sourcePitchSemitones{0};
    std::uint32_t seed{250093u};
    bool tripletRolls{true};
    bool microHumanize{true};
    bool vinylDust{false};
    bool includeDrums{true};
    bool includeBass{true};
    bool includeChords{true};
    bool includeLead{true};
    bool includeTexture{true};
    double renderTailSeconds{1.25};
};

struct CompositionReworkStem {
    std::string name;
    double mixGain{1.0};
    AudioBuffer audio;
};

struct BeatQualityIssue {
    std::string code;
    SampleQualitySeverity severity{SampleQualitySeverity::Info};
    std::string dimension;
    std::string asset;
    std::string message;
};

struct BeatStemQualityReport {
    std::string name;
    std::size_t frames{0u};
    std::size_t eventCount{0u};
    std::size_t audioRegionCount{0u};
    std::size_t audioRegionsPassed{0u};
    std::size_t audioRegionsFailed{0u};
    std::size_t midiEventCount{0u};
    std::size_t activeBars{0u};
    double activeBarPercent{0.0};
    double meanRegionRmsDbfs{-120.0};
    double maxRegionPeakDbfs{-120.0};
    bool timelineAligned{false};
    bool eventMetadataValid{false};
    bool audioRegionsQualityPassed{false};
    bool passed{false};
    SampleQualityReport signal;
};

struct BeatQualityReport {
    bool analyzed{false};
    bool passed{false};
    bool productionReady{false};
    bool arrangementValid{false};
    bool timelineAligned{false};
    bool requiredStemsPresent{false};
    bool eventDurationsValid{false};
    bool audioRegionsQualityValid{false};
    bool signalQualityValid{false};
    std::size_t expectedFrames{0u};
    std::size_t renderedFrames{0u};
    unsigned arrangementScore{0u};
    unsigned completenessScore{0u};
    unsigned signalScore{0u};
    unsigned overallScore{0u};
    std::string summary;
    SampleQualityReport masterSignal;
    std::vector<BeatStemQualityReport> stems;
    std::vector<BeatQualityIssue> issues;
};

// Read-only, deterministic inspection of arrangement coverage, required roles,
// shared track length, event bounds and the measured signal quality of every lane.
[[nodiscard]] BeatQualityReport analyzeBeatQuality(
    const CompositionReworkOptions& options,
    const std::vector<CompositionBlock>& arrangement,
    const std::vector<CompositionReworkStem>& stems,
    const AudioBuffer& mix);

struct CompositionReworkResult {
    AudioBuffer mix;
    std::vector<CompositionReworkStem> stems;
    std::vector<CompositionBlock> arrangement;
    BeatQualityReport quality;
    std::string error;

    explicit operator bool() const noexcept {
        return error.empty() && quality.analyzed && quality.passed && !mix.samples.empty();
    }
};

std::string validateCompositionRework(const CompositionReworkOptions& options,
                                      const AudioBuffer* source = nullptr);
CompositionReworkResult renderCompositionRework(const CompositionReworkOptions& options,
                                                 const AudioBuffer* source = nullptr);

} // namespace ventu
