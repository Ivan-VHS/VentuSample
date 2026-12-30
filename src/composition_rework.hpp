#pragma once

#include "generator.hpp"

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
};

struct CompositionReworkStem {
    std::string name;
    double mixGain{1.0};
    AudioBuffer audio;
};

struct CompositionReworkResult {
    AudioBuffer mix;
    std::vector<CompositionReworkStem> stems;
    std::vector<CompositionBlock> arrangement;
    std::string error;

    explicit operator bool() const noexcept {
        return error.empty() && !mix.samples.empty();
    }
};

std::string validateCompositionRework(const CompositionReworkOptions& options,
                                      const AudioBuffer* source = nullptr);
CompositionReworkResult renderCompositionRework(const CompositionReworkOptions& options,
                                                 const AudioBuffer* source = nullptr);

} // namespace ventu
