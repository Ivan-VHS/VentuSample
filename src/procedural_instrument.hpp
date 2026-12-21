#pragma once

#include "generator.hpp"

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace ventu::procedural {

enum class Archetype : std::uint8_t {
    LivingString,
    ModalBody,
    HybridWaveguide,
    VirtualAnalog
};

/* All continuous genes are normalized to [0, 1]. */
struct InstrumentGenome {
    std::uint32_t seed{0x6D2B79F5u};
    Archetype archetype{Archetype::LivingString};
    float brightness{0.55F};
    float damping{0.72F};
    float inharmonicity{0.18F};
    float attackChaos{0.35F};
    float bodyResonance{0.45F};
    float analogDrift{0.25F};
    float warmthDrive{0.30F};
    float stereoSpread{0.40F};

    [[nodiscard]] bool valid() const noexcept;
};

struct RenderLimits {
    std::uint32_t sampleRate{48000u};
    std::size_t maxFrames{48000u * 16u};
    std::size_t maxVoices{16u};
};

struct QualityReport {
    double peak{0.0};
    double rms{0.0};
    double dcOffset{0.0};
    double attackCentroidHz{0.0};
    double sustainCentroidHz{0.0};
    double stereoCorrelation{0.0};
    double fitness{0.0};
    bool viable{false};
};

struct RenderResult {
    AudioBuffer audio;
    QualityReport quality;
    std::string error;

    [[nodiscard]] explicit operator bool() const noexcept {
        return error.empty() && !audio.samples.empty();
    }
};

/*
 * Deterministic offline procedural instrument renderer.
 * prepare() allocates voice state and delay lines; render() writes a bounded
 * stereo AudioBuffer that can be passed directly to VentuSample's WAV/export
 * and analysis pipeline. This is not a VST3 host or a live device callback.
 */
class InstrumentEngine final {
public:
    InstrumentEngine();
    ~InstrumentEngine();
    InstrumentEngine(const InstrumentEngine&) = delete;
    InstrumentEngine& operator=(const InstrumentEngine&) = delete;

    [[nodiscard]] bool prepare(const RenderLimits& limits, std::string& error);
    void reset() noexcept;

    [[nodiscard]] RenderResult render(const InstrumentGenome& genome,
                                      std::span<const MidiNoteEvent> notes,
                                      std::size_t frameCount);

    [[nodiscard]] static InstrumentGenome mutate(const InstrumentGenome& parent,
                                                 float amount,
                                                 std::uint32_t mutationSeed) noexcept;
    [[nodiscard]] static InstrumentGenome crossover(const InstrumentGenome& a,
                                                     const InstrumentGenome& b,
                                                     std::uint32_t childSeed) noexcept;
    [[nodiscard]] static QualityReport evaluate(const AudioBuffer& audio) noexcept;

private:
    struct Voice;
    RenderLimits limits_{};
    std::vector<Voice> voices_;
    std::uint64_t ageCounter_{0u};
    float dcInputLeft_{0.0F};
    float dcInputRight_{0.0F};
    float dcOutputLeft_{0.0F};
    float dcOutputRight_{0.0F};
    bool prepared_{false};
};

} // namespace ventu::procedural
