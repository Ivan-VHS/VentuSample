#include "composition_rework.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <random>
#include <utility>

namespace ventu {
namespace {

constexpr double kPi = 3.14159265358979323846;
constexpr double kTwoPi = 2.0 * kPi;
constexpr std::size_t kMaxFrames = 5'600'000u;
constexpr std::array<int, 8> kCrateOrder{0, 2, 1, 3, 4, 6, 5, 7};

struct SectionState {
    CompositionBlockKind kind{CompositionBlockKind::Theme};
    int energy{70};
    double chordGain{1.0};
    double leadGain{1.0};
    double bassGain{1.0};
    double drumGain{1.0};
    double textureGain{1.0};
};

std::uint32_t seedFor(std::uint32_t seed, std::uint32_t lane) noexcept {
    std::uint32_t value = seed ^ (lane * 0x9E3779B9u) ^ 0xA341316Cu;
    value ^= value >> 16u;
    value *= 0x7FEB352Du;
    value ^= value >> 15u;
    value *= 0x846CA68Bu;
    value ^= value >> 16u;
    return value;
}

double randomUnit(std::mt19937& rng) {
    return static_cast<double>(rng()) / 4294967295.0;
}

std::size_t frameAt(double beats, double framesPerBeat, std::size_t maxFrames) {
    if (!std::isfinite(beats) || beats <= 0.0) return 0u;
    const double raw = beats * framesPerBeat;
    if (raw >= static_cast<double>(maxFrames)) return maxFrames;
    return static_cast<std::size_t>(std::llround(raw));
}

AudioBuffer makeBuffer(int sampleRate, std::size_t frames) {
    AudioBuffer audio;
    audio.sampleRate = sampleRate;
    audio.channels = 2;
    audio.samples.assign(frames * 2u, 0.0F);
    return audio;
}

std::vector<CompositionBlock> buildArrangement(int bars) {
    std::vector<CompositionBlock> blocks;
    const auto add = [&blocks](CompositionBlockKind kind, int first, int count,
                                int energy, const char* label) {
        if (count > 0) blocks.push_back({kind, first, count, energy, label});
    };

    if (bars == 4) {
        add(CompositionBlockKind::Intro, 0, 1, 42, "Intro");
        add(CompositionBlockKind::Theme, 1, 1, 62, "Theme");
        add(CompositionBlockKind::Hook, 2, 1, 95, "Hook");
        add(CompositionBlockKind::Outro, 3, 1, 35, "Outro");
    } else if (bars == 8) {
        add(CompositionBlockKind::Intro, 0, 1, 40, "Intro");
        add(CompositionBlockKind::Theme, 1, 3, 66, "Theme");
        add(CompositionBlockKind::Build, 4, 1, 82, "Build");
        add(CompositionBlockKind::Hook, 5, 1, 100, "Hook");
        add(CompositionBlockKind::Break, 6, 1, 42, "Break");
        add(CompositionBlockKind::Outro, 7, 1, 32, "Outro");
    } else if (bars == 16) {
        add(CompositionBlockKind::Intro, 0, 2, 40, "Intro");
        add(CompositionBlockKind::Theme, 2, 4, 64, "Theme A");
        add(CompositionBlockKind::Build, 6, 2, 86, "Build");
        add(CompositionBlockKind::Hook, 8, 4, 100, "Main Hook");
        add(CompositionBlockKind::Break, 12, 2, 39, "Break");
        add(CompositionBlockKind::Return, 14, 1, 92, "Return");
        add(CompositionBlockKind::Outro, 15, 1, 28, "Outro");
    } else if (bars == 32) {
        add(CompositionBlockKind::Intro, 0, 4, 40, "Intro");
        add(CompositionBlockKind::Theme, 4, 8, 68, "Verse A");
        add(CompositionBlockKind::Build, 12, 4, 84, "Build");
        add(CompositionBlockKind::Hook, 16, 8, 100, "Main Hook");
        add(CompositionBlockKind::Break, 24, 4, 42, "Bridge Break");
        add(CompositionBlockKind::Outro, 28, 4, 32, "Outro");
    } else if (bars == 48) {
        add(CompositionBlockKind::Intro, 0, 4, 38, "Intro");
        add(CompositionBlockKind::Theme, 4, 8, 68, "Verse A");
        add(CompositionBlockKind::Build, 12, 4, 84, "Pre-Hook Build");
        add(CompositionBlockKind::Hook, 16, 8, 100, "Main Hook");
        add(CompositionBlockKind::Theme, 24, 8, 66, "Verse B");
        add(CompositionBlockKind::Hook, 32, 8, 100, "Final Hook");
        add(CompositionBlockKind::Break, 40, 4, 40, "Bridge Break");
        add(CompositionBlockKind::Outro, 44, 4, 30, "Outro");
    }
    return blocks;
}

SectionState stateAtBar(const std::vector<CompositionBlock>& blocks, int bar,
                        int energyPercent) {
    SectionState state;
    for (const auto& block : blocks) {
        if (bar >= block.firstBar && bar < block.firstBar + block.barCount) {
            state.kind = block.kind;
            state.energy = std::clamp(block.energyPercent * energyPercent / 100, 0, 120);
            break;
        }
    }
    const double scale = static_cast<double>(state.energy) / 78.0;
    state.chordGain = scale * (state.kind == CompositionBlockKind::Break ? 0.60 : 1.0);
    state.leadGain = scale * (state.kind == CompositionBlockKind::Intro ||
                              state.kind == CompositionBlockKind::Outro ? 0.42 : 1.0);
    state.bassGain = scale * (state.kind == CompositionBlockKind::Break ? 0.38 : 1.0);
    state.drumGain = scale * (state.kind == CompositionBlockKind::Intro ||
                              state.kind == CompositionBlockKind::Break ||
                              state.kind == CompositionBlockKind::Outro ? 0.58 : 1.0);
    state.textureGain = std::clamp(0.62 + scale * 0.36, 0.45, 1.25);
    return state;
}

void renderTexture(CompositionReworkStem& stem, const CompositionReworkOptions& options,
                   const std::vector<CompositionBlock>& blocks, std::mt19937& rng) {
    const std::size_t frames = stem.audio.frames();
    const double rate = static_cast<double>(stem.audio.sampleRate);
    double low = 0.0;
    double slow = 0.0;
    for (std::size_t frame = 0u; frame < frames; ++frame) {
        const int bar = static_cast<int>(std::min<double>(
            static_cast<double>(options.bars - 1),
            std::floor(static_cast<double>(frame) / rate * static_cast<double>(options.bpm) / 240.0)));
        const SectionState section = stateAtBar(blocks, bar, options.energyPercent);
        const double noise = randomUnit(rng) * 2.0 - 1.0;
        low += 0.025 * (noise - low);
        slow += 0.002 * (low - slow);
        const double movement = 0.72 + 0.28 * std::sin(kTwoPi * 0.07 *
            static_cast<double>(frame) / rate);
        const double sample = (low - slow) * 0.016 * section.textureGain * movement;
        const std::size_t index = frame * 2u;
        stem.audio.samples[index] += static_cast<float>(sample * 0.93);
        stem.audio.samples[index + 1u] += static_cast<float>(sample * 0.87);
    }
    if (frames > 0u)
        stem.audio.audioRegions.push_back({0u, frames, frames});
}

void renderSource(CompositionReworkStem& stem, const AudioBuffer& source,
                  const CompositionReworkOptions& options, double framesPerBeat,
                  std::mt19937& rng) {
    if (source.frames() < 32u || source.samples.empty()) return;
    const std::size_t sourceChannels = static_cast<std::size_t>(source.channels);
    const std::size_t sliceFrames = source.frames() / kCrateOrder.size();
    if (sliceFrames < 4u) return;
    const double pitchRatio = std::pow(2.0,
        static_cast<double>(options.sourcePitchSemitones) / 12.0);
    const double blend = static_cast<double>(options.sourceBlendPercent) / 100.0 * 0.78;
    const std::size_t barFrames = std::max<std::size_t>(
        1u, frameAt(4.0, framesPerBeat, stem.audio.frames()));
    const std::size_t fadeFrames = std::max<std::size_t>(
        1u, static_cast<std::size_t>(stem.audio.sampleRate) * 24u / 1000u);

    for (int bar = 0; bar < options.bars; ++bar) {
        const std::size_t phraseIndex = static_cast<std::size_t>(bar) % kCrateOrder.size();
        const int slice = kCrateOrder[phraseIndex];
        const std::size_t sourceStart = static_cast<std::size_t>(slice) * sliceFrames;
        const std::size_t outputStart = static_cast<std::size_t>(bar) * barFrames;
        if (outputStart < stem.audio.frames()) {
            const std::size_t regionFrames = std::min(barFrames, stem.audio.frames() - outputStart);
            stem.audio.audioRegions.push_back({outputStart, regionFrames, regionFrames});
        }
        for (std::size_t frame = 0u; frame < barFrames && outputStart + frame < stem.audio.frames(); ++frame) {
            const double rawPosition = static_cast<double>(frame) *
                static_cast<double>(sliceFrames) / static_cast<double>(barFrames) * pitchRatio;
            const double wrapped = std::fmod(rawPosition, static_cast<double>(sliceFrames));
            const std::size_t sourceIndex = static_cast<std::size_t>(wrapped);
            const std::size_t nextIndex = (sourceIndex + 1u) % sliceFrames;
            const double fraction = wrapped - static_cast<double>(sourceIndex);
            const std::size_t a = (sourceStart + sourceIndex) * sourceChannels;
            const std::size_t b = (sourceStart + nextIndex) * sourceChannels;
            const double leftA = source.samples[a];
            const double leftB = source.samples[b];
            const double rightA = source.channels == 2 ? source.samples[a + 1u] : leftA;
            const double rightB = source.channels == 2 ? source.samples[b + 1u] : leftB;
            const double left = leftA + (leftB - leftA) * fraction;
            const double right = rightA + (rightB - rightA) * fraction;
            const std::size_t edgeDistance = std::min(frame, barFrames - 1u - frame);
            const double fade = std::min(1.0, static_cast<double>(edgeDistance) /
                                               static_cast<double>(fadeFrames));
            const double variation = 0.94 + 0.06 * std::sin(
                kTwoPi * static_cast<double>(frame) / static_cast<double>(barFrames));
            const double gain = blend * fade * variation;
            const std::size_t destination = (outputStart + frame) * 2u;
            stem.audio.samples[destination] += static_cast<float>(left * gain);
            stem.audio.samples[destination + 1u] += static_cast<float>(right * gain);
        }
        (void)rng;
    }
}

bool appendProductionLane(CompositionReworkStem& destination,
                          const CompositionReworkOptions& options,
                          const CompositionBlock& block,
                          Target target,
                          int laneIndex,
                          int sectionVariation,
                          double laneGain,
                          std::string& error) {
    Parameters parameters;
    parameters.style = options.style;
    parameters.target = target;
    parameters.scale = options.scale;
    parameters.sampler = options.sampler;
    parameters.timbre = options.timbre;
    parameters.bpm = options.bpm;
    parameters.rootNote = options.rootNote;
    parameters.bars = block.barCount;
    parameters.renderTailSeconds = options.renderTailSeconds;
    parameters.variations = 1;
    parameters.seed = static_cast<int>(options.seed % 2'000'000'000u);
    parameters.swingPercent = options.swingPercent;
    parameters.densityPercent = std::clamp(
        options.densityPercent * options.energyPercent * block.energyPercent / 10'000,
        0, 100);
    parameters.gritPercent = options.gritPercent;
    parameters.saturationPercent = options.saturationPercent;
    parameters.stereoPercent = options.stereoPercent;
    parameters.highPassHz = std::clamp(
        options.highPassHz, 0, static_cast<int>(options.sampleRate * 0.35));
    parameters.lowPassHz = std::clamp(
        options.lowPassHz, parameters.highPassHz + 100,
        std::max(parameters.highPassHz + 100,
                 static_cast<int>(options.sampleRate * 0.49)));
    parameters.snareOffsetMs = options.snareOffsetMs;
    parameters.sampleRate = options.sampleRate;
    parameters.proceduralInstrumentPath = options.proceduralInstrumentPath;
    parameters.busCompressionRatio = options.busCompressionRatio;
    parameters.sourceMixPercent = 0;
    parameters.tripletRolls = options.tripletRolls;
    parameters.microHumanize = options.microHumanize;
    parameters.vinylDust = options.vinylDust;
    parameters.stochasticEnabled = false;
    parameters.masteringEnabled = false;
    parameters.livingEnhancementEnabled = false;
    parameters.bypassMasterBus = true;
    parameters.normalizePeak = false;
    parameters.normalizeIntegratedLoudness = false;

    // Hooks share the same phrase seed in both appearances. Verses intentionally
    // use different seeds so their rhythm and melodic details evolve.
    const int variation = sectionVariation * 16 + laneIndex;
    AudioBuffer phrase = render(parameters, variation, {}, nullptr);
    double phrasePeak = 0.0;
    for (const float sample : phrase.samples) {
        if (!std::isfinite(static_cast<double>(sample))) {
            error = "Production DSP returned non-finite audio in " + destination.name + ".";
            return false;
        }
        phrasePeak = std::max(phrasePeak, std::abs(static_cast<double>(sample)));
    }
    if (phrase.samples.empty() || phrase.channels != 2 ||
        phrase.sampleRate != options.sampleRate || phrasePeak < 1.0e-7) {
        error = "Production DSP returned an empty or silent " + destination.name + " phrase.";
        return false;
    }

    const double sectionEnergy = static_cast<double>(block.energyPercent) / 100.0;
    const double globalEnergy = static_cast<double>(options.energyPercent) / 100.0;
    const double sectionGain = 0.36 + 0.64 * sectionEnergy * globalEnergy;
    const std::size_t firstFrame = frameAt(
        static_cast<double>(block.firstBar * 4),
        60.0 * static_cast<double>(options.sampleRate) /
            static_cast<double>(options.bpm),
        destination.audio.frames());
    const std::size_t availableFrames = destination.audio.frames() - firstFrame;
    const std::size_t copyFrames = std::min(phrase.frames(), availableFrames);
    if (copyFrames == 0u) {
        error = "Production DSP generated a zero-length " + destination.name + " section.";
        return false;
    }

    const double gain = laneGain * sectionGain;
    const std::size_t sampleOffset = firstFrame * 2u;
    for (std::size_t frame = 0u; frame < copyFrames; ++frame) {
        const std::size_t sourceIndex = frame * 2u;
        const std::size_t destinationIndex = sampleOffset + sourceIndex;
        double edge = 1.0;
        const std::size_t edgeFrames = std::min<std::size_t>(
            static_cast<std::size_t>(options.sampleRate * 0.008), copyFrames / 2u);
        if (edgeFrames > 0u && frame < edgeFrames) {
            edge = static_cast<double>(frame) / static_cast<double>(edgeFrames);
        } else if (edgeFrames > 0u && frame >= copyFrames - edgeFrames) {
            edge = static_cast<double>(copyFrames - frame - 1u) /
                   static_cast<double>(edgeFrames);
        }
        destination.audio.samples[destinationIndex] += static_cast<float>(
            static_cast<double>(phrase.samples[sourceIndex]) * gain * edge);
        destination.audio.samples[destinationIndex + 1u] += static_cast<float>(
            static_cast<double>(phrase.samples[sourceIndex + 1u]) * gain * edge);
    }

    for (const auto event : phrase.eventFrames) {
        if (event < phrase.frames() && firstFrame + event < destination.audio.frames())
            destination.audio.eventFrames.push_back(firstFrame + event);
    }
    for (const auto& sourceRegion : phrase.audioRegions) {
        if (sourceRegion.frame >= copyFrames || sourceRegion.durationFrames == 0u) continue;
        const std::size_t destinationFrame = firstFrame + sourceRegion.frame;
        if (destinationFrame >= destination.audio.frames()) continue;
        const std::size_t duration = std::min({
            sourceRegion.durationFrames,
            copyFrames - sourceRegion.frame,
            destination.audio.frames() - destinationFrame
        });
        if (duration > 0u)
            destination.audio.audioRegions.push_back({
                destinationFrame, duration, sourceRegion.requestedDurationFrames
            });
    }
    for (auto note : phrase.midiNotes) {
        if (note.frame < phrase.frames() && firstFrame + note.frame < destination.audio.frames()) {
            note.frame += firstFrame;
            destination.audio.midiNotes.push_back(note);
        }
    }
    return true;
}

int variationForBlock(const CompositionBlock& block) {
    switch (block.kind) {
    case CompositionBlockKind::Intro: return 3;
    case CompositionBlockKind::Theme: return block.firstBar < 24 ? 7 : 13;
    case CompositionBlockKind::Build: return 9;
    case CompositionBlockKind::Hook:
    case CompositionBlockKind::Return: return 11;
    case CompositionBlockKind::Break: return 17;
    case CompositionBlockKind::Outro: return 19;
    }
    return 23;
}

bool renderProductionStem(CompositionReworkStem& stem,
                          const CompositionReworkOptions& options,
                          const std::vector<CompositionBlock>& arrangement,
                          Target target,
                          int laneIndex,
                          double laneGain,
                          std::string& error) {
    for (const auto& block : arrangement) {
        if (!appendProductionLane(stem, options, block, target, laneIndex,
                                  variationForBlock(block), laneGain, error))
            return false;
    }
    return true;
}

void combineStems(CompositionReworkResult& result,
                  const CompositionReworkOptions& options) {
    const std::size_t frames = result.stems.empty() ? 0u : result.stems.front().audio.frames();
    result.mix = makeBuffer(result.stems.front().audio.sampleRate, frames);
    for (const auto& stem : result.stems) {
        const std::size_t count = std::min(result.mix.samples.size(), stem.audio.samples.size());
        for (std::size_t i = 0u; i < count; ++i) {
            result.mix.samples[i] += static_cast<float>(
                static_cast<double>(stem.audio.samples[i]) * stem.mixGain);
        }
        result.mix.midiNotes.insert(result.mix.midiNotes.end(),
                                    stem.audio.midiNotes.begin(), stem.audio.midiNotes.end());
        result.mix.eventFrames.insert(result.mix.eventFrames.end(),
                                      stem.audio.eventFrames.begin(), stem.audio.eventFrames.end());
        result.mix.audioRegions.insert(result.mix.audioRegions.end(),
                                       stem.audio.audioRegions.begin(), stem.audio.audioRegions.end());
    }

    Parameters master;
    master.sampleRate = options.sampleRate;
    master.highPassHz = std::clamp(
        options.highPassHz, 0, static_cast<int>(options.sampleRate * 0.35));
    master.lowPassHz = std::clamp(
        options.lowPassHz, master.highPassHz + 100,
        std::max(master.highPassHz + 100,
                 static_cast<int>(options.sampleRate * 0.49)));
    master.saturationPercent = options.saturationPercent;
    master.busCompressionRatio = options.busCompressionRatio;
    processMasterBus(result.mix, master);

    double peak = 0.0;
    for (float sample : result.mix.samples) {
        peak = std::max(peak, std::abs(static_cast<double>(sample)));
    }
    if (peak > 0.955) {
        const double scale = 0.955 / peak;
        for (float& sample : result.mix.samples)
            sample = static_cast<float>(static_cast<double>(sample) * scale);
    }
    std::sort(result.mix.eventFrames.begin(), result.mix.eventFrames.end());
    std::stable_sort(result.mix.audioRegions.begin(), result.mix.audioRegions.end(),
        [](const AudioRegionEvent& left, const AudioRegionEvent& right) {
            if (left.frame != right.frame) return left.frame < right.frame;
            return left.durationFrames < right.durationFrames;
        });
    std::stable_sort(result.mix.midiNotes.begin(), result.mix.midiNotes.end(),
        [](const MidiNoteEvent& left, const MidiNoteEvent& right) {
            if (left.frame != right.frame) return left.frame < right.frame;
            return static_cast<int>(left.part) < static_cast<int>(right.part);
        });
}



// A deterministic 20 ms release prevents a continuous texture from ending on a
// non-zero final sample and producing a click in the exported WAV.
void applyFinalTailFade(AudioBuffer& audio) {
    if (audio.channels != 2 || audio.sampleRate <= 0) return;
    const std::size_t frames = audio.frames();
    if (frames < 2u) return;
    const std::size_t fadeFrames = std::min<std::size_t>(
        frames, std::max<std::size_t>(2u, static_cast<std::size_t>(audio.sampleRate) / 50u));
    const std::size_t fadeStart = frames - fadeFrames;
    for (std::size_t frame = fadeStart; frame < frames; ++frame) {
        const double position = static_cast<double>(frames - 1u - frame) /
            static_cast<double>(fadeFrames - 1u);
        const double gain = position * position * (3.0 - 2.0 * position);
        const std::size_t offset = frame * 2u;
        audio.samples[offset] = static_cast<float>(
            static_cast<double>(audio.samples[offset]) * gain);
        audio.samples[offset + 1u] = static_cast<float>(
            static_cast<double>(audio.samples[offset + 1u]) * gain);
    }
}

} // namespace

std::string validateCompositionRework(const CompositionReworkOptions& options,
                                      const AudioBuffer* source) {
    if (options.bpm < 60 || options.bpm > 190) return "BPM must be between 60 and 190";
    if (options.bars != 4 && options.bars != 8 && options.bars != 16 &&
        options.bars != 32 && options.bars != 48)
        return "Composition length must be 4, 8, 16, 32 or 48 bars";
    if (options.sampleRate != 22050 && options.sampleRate != 44100 &&
        options.sampleRate != 48000)
        return "Sample rate must be one of the supported 22050, 44100 or 48000 Hz profiles";
    if (options.exportSampleFormat != WavSampleFormat::Pcm16 &&
        options.exportSampleFormat != WavSampleFormat::Pcm24 &&
        options.exportSampleFormat != WavSampleFormat::Float32)
        return "Unsupported WAV export format";
    if (!std::isfinite(options.renderTailSeconds) ||
        options.renderTailSeconds < 1.25 || options.renderTailSeconds > 2.0)
        return "The composition release tail must be between 1.25 and 2 seconds";
    if (options.rootNote < 0 || options.rootNote > 11)
        return "Root note must be a pitch class from 0 to 11";
    if (options.swingPercent < 50 || options.swingPercent > 68)
        return "Swing must be between 50 and 68 percent";
    if (options.energyPercent < 0 || options.energyPercent > 120)
        return "Energy must be between 0 and 120 percent";
    if (options.densityPercent < 0 || options.densityPercent > 100 ||
        options.gritPercent < 0 || options.gritPercent > 100 ||
        options.saturationPercent < 0 || options.saturationPercent > 100 ||
        options.stereoPercent < 0 || options.stereoPercent > 100)
        return "Density, grit, saturation and stereo must be between 0 and 100 percent";
    if (options.highPassHz < 0 || options.lowPassHz < 100 ||
        options.highPassHz >= options.lowPassHz ||
        options.highPassHz >= options.sampleRate / 2 || options.lowPassHz > 20'000)
        return "High-pass and low-pass settings must form a valid audio pass band";
    if (options.snareOffsetMs < -100 || options.snareOffsetMs > 100)
        return "Snare offset must be between -100 and +100 ms";
    if (!std::isfinite(options.busCompressionRatio) ||
        options.busCompressionRatio < 1.0 || options.busCompressionRatio > 12.0)
        return "Bus compression ratio must be between 1:1 and 12:1";
    if (options.sourceBlendPercent < 0 || options.sourceBlendPercent > 100)
        return "Source blend must be between 0 and 100 percent";
    if (options.sourcePitchSemitones < -12 || options.sourcePitchSemitones > 12)
        return "Source pitch must be between -12 and +12 semitones";
    if (options.bars == 48) {
        if (!options.includeDrums)
            return "A full beat requires a complete drum arrangement";
        if (!options.includeBass)
            return "A full beat requires an independent bassline";
        if (!options.includeChords && !options.includeLead &&
            (source == nullptr || options.sourceBlendPercent == 0))
            return "A full beat requires harmony, a motif or a musical source layer";
    }
    if (!options.includeDrums && !options.includeBass && !options.includeChords &&
        !options.includeLead && !options.includeTexture &&
        (source == nullptr || options.sourceBlendPercent == 0)) {
        return "Enable at least one composition layer";
    }
    const double seconds = static_cast<double>(options.bars * 4) * 60.0 /
                           static_cast<double>(options.bpm);
    const double requestedFrames =
        (seconds + options.renderTailSeconds) * static_cast<double>(options.sampleRate);
    if (!std::isfinite(requestedFrames) || requestedFrames < 1.0 ||
        requestedFrames > static_cast<double>(kMaxFrames)) {
        return "Composition exceeds the bounded offline render size";
    }
    if (source != nullptr) {
        if (source->channels != 1 && source->channels != 2)
            return "Source audio must be mono or stereo";
        if (source->sampleRate < 8000 || source->sampleRate > 192000)
            return "Source sample rate is outside the supported range";
        if (source->frames() < 32u || source->frames() > 8'500'000u ||
            source->samples.size() != source->frames() * static_cast<std::size_t>(source->channels))
            return "Source audio is empty, malformed or exceeds the frame limit";
        for (float sample : source->samples) {
            if (!std::isfinite(static_cast<double>(sample)))
                return "Source audio contains a non-finite sample";
        }
    }
    return {};
}


BeatQualityReport analyzeBeatQuality(
    const CompositionReworkOptions& options,
    const std::vector<CompositionBlock>& arrangement,
    const std::vector<CompositionReworkStem>& stems,
    const AudioBuffer& mix) {
    BeatQualityReport report;
    const auto addIssue = [&report](std::string code, SampleQualitySeverity severity,
                                    std::string dimension, std::string asset,
                                    std::string message) {
        report.issues.push_back({std::move(code), severity, std::move(dimension),
                                 std::move(asset), std::move(message)});
    };

    const bool supportedBars = options.bars == 4 || options.bars == 8 ||
        options.bars == 16 || options.bars == 32 || options.bars == 48;
    const bool supportedSampleRate = options.sampleRate == 22050 ||
        options.sampleRate == 44100 || options.sampleRate == 48000;
    const bool supportedSampleFormat =
        options.exportSampleFormat == WavSampleFormat::Pcm16 ||
        options.exportSampleFormat == WavSampleFormat::Pcm24 ||
        options.exportSampleFormat == WavSampleFormat::Float32;
    if (options.bpm < 60 || options.bpm > 190 || !supportedBars ||
        !supportedSampleRate || !supportedSampleFormat ||
        !std::isfinite(options.renderTailSeconds) ||
        options.renderTailSeconds < 1.25 || options.renderTailSeconds > 2.0) {
        addIssue("beat.request.invalid", SampleQualitySeverity::Error, "request",
                 "beat", "Tempo, bar count or sample rate is outside the supported composition profile.");
        report.summary = "REJECTED: invalid Beat Quality Control request.";
        return report;
    }

    const double requestedFrames = (
        static_cast<double>(options.bars * 4) * 60.0 /
        static_cast<double>(options.bpm) + options.renderTailSeconds) *
        static_cast<double>(options.sampleRate);
    if (!std::isfinite(requestedFrames) || requestedFrames < 1.0 ||
        requestedFrames > static_cast<double>(kMaxFrames)) {
        addIssue("beat.timeline.expected_length_invalid", SampleQualitySeverity::Error,
                 "timeline", "master", "The expected musical timeline exceeds the supported render bounds.");
        report.summary = "REJECTED: invalid expected track duration.";
        return report;
    }

    report.analyzed = true;
    report.expectedFrames = static_cast<std::size_t>(std::llround(requestedFrames));
    report.renderedFrames = mix.channels > 0
        ? mix.samples.size() / static_cast<std::size_t>(mix.channels) : 0u;

    std::size_t nextBar = 0u;
    report.arrangementValid = !arrangement.empty();
    const std::size_t totalBars = static_cast<std::size_t>(options.bars);
    for (const auto& block : arrangement) {
        if (block.firstBar < 0 || block.barCount <= 0 ||
            static_cast<std::size_t>(block.firstBar) != nextBar ||
            block.label.empty() || nextBar > totalBars ||
            static_cast<std::size_t>(block.barCount) > totalBars - nextBar) {
            report.arrangementValid = false;
            break;
        }
        nextBar += static_cast<std::size_t>(block.barCount);
    }
    report.arrangementValid = report.arrangementValid && nextBar == totalBars;
    if (!report.arrangementValid) {
        addIssue("beat.arrangement.coverage_mismatch", SampleQualitySeverity::Error,
                 "content", "arrangement",
                 "Named sections must be ordered, contiguous, non-overlapping and cover the requested bar count.");
    }

    const auto validTimelineAudio = [&options, &report](const AudioBuffer& audio) {
        return audio.channels == 2 && audio.sampleRate == options.sampleRate &&
            !audio.samples.empty() && audio.samples.size() % 2u == 0u &&
            audio.frames() == report.expectedFrames;
    };
    report.timelineAligned = validTimelineAudio(mix);
    if (!report.timelineAligned) {
        addIssue("beat.master.timeline_mismatch", SampleQualitySeverity::Error,
                 "timeline", "master",
                 "Master length, channel count or sample rate does not match the requested musical timeline.");
    }

    std::vector<std::string> requiredNames;
    if (options.includeChords) requiredNames.emplace_back("Harmony");
    if (options.includeLead) requiredNames.emplace_back("Main Motif");
    if (options.includeBass) requiredNames.emplace_back("Bassline");
    if (options.includeDrums) {
        requiredNames.emplace_back("Kick");
        requiredNames.emplace_back("Snare");
        requiredNames.emplace_back("Hi_Hat_Percussion");
    }
    if (options.includeTexture) requiredNames.emplace_back("Vinyl Texture");

    report.requiredStemsPresent = true;
    for (const auto& required : requiredNames) {
        const auto count = std::count_if(stems.begin(), stems.end(),
            [&required](const CompositionReworkStem& stem) { return stem.name == required; });
        if (count != 1) {
            report.requiredStemsPresent = false;
            addIssue("beat.content.required_stem_missing", SampleQualitySeverity::Error,
                     "content", required,
                     "An enabled musical role is missing or appears more than once.");
        }
    }

    SampleQualityProfile stemProfile;
    stemProfile.minimumRmsDbfs = -80.0;
    stemProfile.truePeakCeilingDbtp = -0.5;
    stemProfile.passingScore = 55u;
    SampleQualityProfile masterProfile;
    masterProfile.minimumRmsDbfs = -72.0;
    masterProfile.truePeakCeilingDbtp = -0.3;
    masterProfile.passingScore = 65u;
    SampleQualityOptions analysisOptions;
    analysisOptions.maxRounds = 654u;
    analysisOptions.stableRounds = 2u;

    unsigned signalTotal = 0u;
    unsigned signalCount = 0u;
    bool allStemSignalsPassed = true;
    bool allEventMetadataValid = true;
    bool allAudioRegionsQualityPassed = true;

    for (const auto& stem : stems) {
        BeatStemQualityReport stemReport;
        stemReport.name = stem.name;
        stemReport.frames = stem.audio.channels > 0
            ? stem.audio.samples.size() / static_cast<std::size_t>(stem.audio.channels) : 0u;
        stemReport.eventCount = stem.audio.eventFrames.size();
        stemReport.audioRegionCount = stem.audio.audioRegions.size();
        stemReport.midiEventCount = stem.audio.midiNotes.size();
        stemReport.timelineAligned = validTimelineAudio(stem.audio);
        if (!stemReport.timelineAligned) {
            addIssue("beat.stem.timeline_mismatch", SampleQualitySeverity::Error,
                     "timeline", stem.name,
                     "Stem duration, channel count or sample rate differs from the master timeline.");
        }

        const bool eventfulRole = stem.name != "Vinyl Texture" &&
                                  stem.name != "Source Rework";
        stemReport.eventMetadataValid = stemReport.timelineAligned;
        std::vector<bool> activeBars(totalBars, false);

        if (stemReport.timelineAligned) {
            const std::size_t frames = stemReport.frames;
            for (const std::size_t eventFrame : stem.audio.eventFrames) {
                if (eventFrame >= frames) {
                    stemReport.eventMetadataValid = false;
                    continue;
                }
                const std::size_t bar = std::min(totalBars - 1u,
                    static_cast<std::size_t>(
                        static_cast<long double>(eventFrame) * static_cast<long double>(totalBars) /
                        static_cast<long double>(std::max<std::size_t>(1u, frames))));
                activeBars[bar] = true;
            }

            for (const auto& note : stem.audio.midiNotes) {
                const bool noteValid = note.frame < frames && note.durationFrames > 0u &&
                    note.durationFrames <= frames - std::min(note.frame, frames) &&
                    note.note >= 0 && note.note <= 127 &&
                    note.velocity >= 1 && note.velocity <= 127 && note.channel <= 15u;
                if (!noteValid) {
                    stemReport.eventMetadataValid = false;
                    continue;
                }
                const std::size_t bar = std::min(totalBars - 1u,
                    static_cast<std::size_t>(
                        static_cast<long double>(note.frame) * static_cast<long double>(totalBars) /
                        static_cast<long double>(std::max<std::size_t>(1u, frames))));
                activeBars[bar] = true;
            }

            // Exact PCM regions are supplied by the sound generators, not inferred
            // from MIDI. Validate the duration and inspect every sample in every sound.
            long double regionRmsTotal = 0.0L;
            std::size_t measuredRegions = 0u;
            double maxRegionPeak = 0.0;
            for (const auto& region : stem.audio.audioRegions) {
                const bool regionValid = region.frame < frames &&
                    region.durationFrames > 0u &&
                    region.durationFrames <= frames - std::min(region.frame, frames) &&
                    region.requestedDurationFrames > 0u &&
                    region.requestedDurationFrames == region.durationFrames;
                if (!regionValid) {
                    stemReport.eventMetadataValid = false;
                    ++stemReport.audioRegionsFailed;
                    continue;
                }

                const std::size_t firstBar = std::min(totalBars - 1u,
                    static_cast<std::size_t>(
                        static_cast<long double>(region.frame) * static_cast<long double>(totalBars) /
                        static_cast<long double>(frames)));
                const std::size_t lastFrame = region.frame + region.durationFrames - 1u;
                const std::size_t lastBar = std::min(totalBars - 1u,
                    static_cast<std::size_t>(
                        static_cast<long double>(lastFrame) * static_cast<long double>(totalBars) /
                        static_cast<long double>(frames)));
                for (std::size_t bar = firstBar; bar <= lastBar; ++bar)
                    activeBars[bar] = true;

                long double sampleSum = 0.0L;
                long double sampleEnergy = 0.0L;
                std::size_t sampleCount = 0u;
                double regionPeak = 0.0;
                bool finiteRegion = true;
                bool clippedRegion = false;
                for (std::size_t frame = region.frame;
                     frame < region.frame + region.durationFrames; ++frame) {
                    for (std::size_t channel = 0u; channel < channels; ++channel) {
                        const double sample = static_cast<double>(
                            stem.audio.samples[frame * channels + channel]);
                        if (!std::isfinite(sample)) {
                            finiteRegion = false;
                            continue;
                        }
                        sampleSum += sample;
                        sampleEnergy += static_cast<long double>(sample) * sample;
                        regionPeak = std::max(regionPeak, std::abs(sample));
                        clippedRegion = clippedRegion || std::abs(sample) >= 0.999;
                        ++sampleCount;
                    }
                }

                if (sampleCount == 0u) {
                    ++stemReport.audioRegionsFailed;
                    continue;
                }
                const double regionRms = std::sqrt(static_cast<double>(
                    sampleEnergy / static_cast<long double>(sampleCount)));
                const double dcOffset = std::abs(static_cast<double>(
                    sampleSum / static_cast<long double>(sampleCount)));
                regionRmsTotal += static_cast<long double>(regionRms);
                ++measuredRegions;
                maxRegionPeak = std::max(maxRegionPeak, regionPeak);

                const bool silentRegion = regionRms <= 1.0e-7;
                const bool excessiveDc = dcOffset > 0.05;
                const bool passedRegion = finiteRegion && !clippedRegion &&
                    !silentRegion && !excessiveDc;
                if (passedRegion) {
                    ++stemReport.audioRegionsPassed;
                } else {
                    ++stemReport.audioRegionsFailed;
                }
                if (dcOffset > 0.005 && !excessiveDc) {
                    addIssue("beat.audio_region.dc_offset", SampleQualitySeverity::Warning,
                             "hi_fi", stem.name,
                             "At least one sound region has measurable DC offset above the preferred threshold.");
                }
            }
            if (measuredRegions > 0u) {
                const double meanRegionRms = static_cast<double>(
                    regionRmsTotal / static_cast<long double>(measuredRegions));
                stemReport.meanRegionRmsDbfs = meanRegionRms > 0.0
                    ? 20.0 * std::log10(meanRegionRms) : -120.0;
            }
            stemReport.maxRegionPeakDbfs = maxRegionPeak > 0.0
                ? 20.0 * std::log10(maxRegionPeak) : -120.0;

            // Read the rendered PCM to measure actual audible bar occupancy.
            const std::size_t channels = static_cast<std::size_t>(stem.audio.channels);
            for (std::size_t bar = 0u; bar < totalBars; ++bar) {
                const std::size_t first = static_cast<std::size_t>(
                    static_cast<long double>(frames) * static_cast<long double>(bar) /
                    static_cast<long double>(totalBars));
                const std::size_t last = static_cast<std::size_t>(
                    static_cast<long double>(frames) * static_cast<long double>(bar + 1u) /
                    static_cast<long double>(totalBars));
                long double energy = 0.0L;
                std::size_t sampleCount = 0u;
                for (std::size_t frame = first; frame < last; ++frame) {
                    for (std::size_t channel = 0u; channel < channels; ++channel) {
                        const long double sample = static_cast<long double>(
                            stem.audio.samples[frame * channels + channel]);
                        energy += sample * sample;
                        ++sampleCount;
                    }
                }
                if (sampleCount > 0u) {
                    const double rms = std::sqrt(static_cast<double>(
                        energy / static_cast<long double>(sampleCount)));
                    if (rms > 1.0e-5) activeBars[bar] = true;
                }
            }
        }

        stemReport.activeBars = static_cast<std::size_t>(
            std::count(activeBars.begin(), activeBars.end(), true));
        stemReport.activeBarPercent = 100.0 * static_cast<double>(stemReport.activeBars) /
            static_cast<double>(totalBars);

        if (eventfulRole && stemReport.audioRegionCount == 0u) {
            stemReport.eventMetadataValid = false;
            addIssue("beat.audio_regions.missing", SampleQualitySeverity::Error,
                     "content", stem.name,
                     "The musical stem has no exact rendered PCM event-region metadata.");
        }
        stemReport.audioRegionsQualityPassed =
            stemReport.audioRegionsFailed == 0u &&
            (!eventfulRole || stemReport.audioRegionCount > 0u) &&
            stemReport.audioRegionsPassed == stemReport.audioRegionCount;
        if (!stemReport.audioRegionsQualityPassed) {
            allAudioRegionsQualityPassed = false;
            addIssue("beat.audio_region.quality_failed", SampleQualitySeverity::Error,
                     "hi_fi", stem.name,
                     "At least one rendered sound region is silent, non-finite, clipped, excessively DC-offset, truncated or outside the track.");
        }
        if (eventfulRole && stemReport.eventCount == 0u &&
            stemReport.midiEventCount == 0u) {
            stemReport.eventMetadataValid = false;
            addIssue("beat.events.missing", SampleQualitySeverity::Error,
                     "content", stem.name,
                     "The musical stem has no scheduled onset or MIDI-note evidence.");
        }
        if (!stemReport.eventMetadataValid) {
            allEventMetadataValid = false;
            addIssue("beat.events.out_of_bounds", SampleQualitySeverity::Error,
                     "timing", stem.name,
                     "An onset, MIDI note or exact PCM region is invalid, has zero duration, was truncated or extends beyond the track.");
        } else if (eventfulRole && stemReport.activeBars == 0u) {
            addIssue("beat.stem.silent", SampleQualitySeverity::Error,
                     "content", stem.name, "The stem has no measurable audible bar activity.");
        } else if (eventfulRole && stemReport.activeBarPercent < 20.0) {
            addIssue("beat.stem.low_occupancy", SampleQualitySeverity::Warning,
                     "density", stem.name,
                     "The stem is active in fewer than one fifth of bars; review the intended arrangement gaps.");
        }

        if (stemReport.timelineAligned)
            stemReport.signal = analyzeSampleQuality(stem.audio, stemProfile, analysisOptions);
        stemReport.passed = stemReport.timelineAligned && stemReport.eventMetadataValid &&
            stemReport.audioRegionsQualityPassed &&
            stemReport.signal.valid && stemReport.signal.passed;
        allStemSignalsPassed = allStemSignalsPassed &&
            stemReport.timelineAligned && stemReport.signal.valid && stemReport.signal.passed;
        if (stemReport.signal.valid) {
            signalTotal += stemReport.signal.technicalScore;
            ++signalCount;
        } else {
            addIssue("beat.stem.signal_invalid", SampleQualitySeverity::Error,
                     "hi_fi", stem.name, "The stem could not be measured as a valid audio signal.");
        }
        if (stemReport.signal.valid && !stemReport.signal.passed) {
            addIssue("beat.stem.signal_rejected", SampleQualitySeverity::Error,
                     "hi_fi", stem.name, "The stem did not pass the technical signal-quality profile.");
        }
        report.stems.push_back(std::move(stemReport));
    }

    if (validTimelineAudio(mix))
        report.masterSignal = analyzeSampleQuality(mix, masterProfile, analysisOptions);
    if (!report.masterSignal.valid) {
        addIssue("beat.master.signal_invalid", SampleQualitySeverity::Error,
                 "hi_fi", "master", "The master could not be measured as a valid audio signal.");
    } else {
        signalTotal += report.masterSignal.technicalScore;
        ++signalCount;
        if (!report.masterSignal.passed) {
            addIssue("beat.master.signal_rejected", SampleQualitySeverity::Error,
                     "hi_fi", "master", "The master did not pass the technical signal-quality profile.");
        }
    }

    report.eventDurationsValid = allEventMetadataValid;
    report.audioRegionsQualityValid = allAudioRegionsQualityPassed;
    report.signalQualityValid = allStemSignalsPassed &&
        report.masterSignal.valid && report.masterSignal.passed;
    report.timelineAligned = report.timelineAligned &&
        std::all_of(report.stems.begin(), report.stems.end(),
            [](const BeatStemQualityReport& stem) { return stem.timelineAligned; });

    report.arrangementScore = report.arrangementValid ? 100u : 0u;
    report.completenessScore = report.requiredStemsPresent && report.eventDurationsValid &&
        report.audioRegionsQualityValid ? 100u : 0u;
    report.signalScore = signalCount == 0u ? 0u : signalTotal / signalCount;
    report.overallScore = (
        report.arrangementScore * 30u +
        (report.timelineAligned ? 100u : 0u) * 25u +
        report.completenessScore * 20u +
        report.signalScore * 25u) / 100u;

    const bool hasError = std::any_of(report.issues.begin(), report.issues.end(),
        [](const BeatQualityIssue& issue) {
            return issue.severity == SampleQualitySeverity::Error;
        });
    report.passed = report.arrangementValid && report.timelineAligned &&
        report.requiredStemsPresent && report.eventDurationsValid &&
        report.audioRegionsQualityValid && report.signalQualityValid && !hasError;

    const bool hiFiRate = options.sampleRate >= 44100;
    const bool hiFiFormat = options.exportSampleFormat != WavSampleFormat::Pcm16;
    report.productionReady = report.passed && hiFiRate && hiFiFormat;
    if (!hiFiRate) {
        addIssue("beat.hifi.preview_rate", SampleQualitySeverity::Warning,
                 "hi_fi", "master",
                 "Sample rate below 44.1 kHz: keep this render labelled as a preview.");
    }
    if (!hiFiFormat) {
        addIssue("beat.hifi.preview_bit_depth", SampleQualitySeverity::Warning,
                 "hi_fi", "export",
                 "PCM16 is preview delivery; use PCM24 or Float32 for the Hi-Fi export.");
    }

    if (!report.passed) {
        report.summary = "REJECTED: Beat Quality Control found a structural, timing or signal-quality failure.";
        const auto firstError = std::find_if(report.issues.begin(), report.issues.end(),
            [](const BeatQualityIssue& issue) {
                return issue.severity == SampleQualitySeverity::Error;
            });
        if (firstError != report.issues.end())
            report.summary += " First issue: " + firstError->code + " (" + firstError->asset + ").";
    } else if (!report.productionReady) {
        report.summary = "REVIEW: composition and signal checks passed, but the export profile is preview-only.";
    } else {
        report.summary = "READY: arrangement, required stems, event bounds and every stem/master signal passed the Hi-Fi production gate.";
    }
    return report;
}


CompositionReworkResult renderCompositionRework(const CompositionReworkOptions& options,
                                                 const AudioBuffer* source) {
    CompositionReworkResult result;
    result.error = validateCompositionRework(options, source);
    if (!result.error.empty()) return result;

    const double beatsPerMinute = static_cast<double>(options.bpm);
    const double framesPerBeat = 60.0 * static_cast<double>(options.sampleRate) / beatsPerMinute;
    const double totalBeats = static_cast<double>(options.bars * 4);
    const std::size_t totalFrames = static_cast<std::size_t>(std::llround(
        totalBeats * framesPerBeat + options.renderTailSeconds * options.sampleRate));
    if (totalFrames == 0u || totalFrames > kMaxFrames) {
        result.error = "Composition frame count is outside the safe render bound";
        return result;
    }

    result.arrangement = buildArrangement(options.bars);
    const std::uint32_t seed = options.seed;

    if (source != nullptr && options.sourceBlendPercent > 0) {
        CompositionReworkStem sampleStem;
        sampleStem.name = "Source Rework";
        sampleStem.mixGain = 0.78;
        sampleStem.audio = makeBuffer(options.sampleRate, totalFrames);
        std::mt19937 sourceRng(seedFor(seed, 1u));
        renderSource(sampleStem, *source, options, framesPerBeat, sourceRng);
        result.stems.push_back(std::move(sampleStem));
    }

    const auto makeProductionStem = [&](const char* name, double mixGain,
                                        Target target, int laneIndex) {
        CompositionReworkStem stem;
        stem.name = name;
        stem.mixGain = mixGain;
        stem.audio = makeBuffer(options.sampleRate, totalFrames);
        if (!renderProductionStem(stem, options, result.arrangement, target,
                                  laneIndex, 1.0, result.error))
            return false;
        result.stems.push_back(std::move(stem));
        return true;
    };

    if (options.includeChords &&
        !makeProductionStem("Harmony", 0.92, Target::Harmony, 1)) return result;
    if (options.includeLead &&
        !makeProductionStem("Main Motif", 0.90, Target::Lead, 2)) return result;
    if (options.includeBass &&
        !makeProductionStem("Bassline", 1.00, Target::Bass, 3)) return result;
    if (options.includeDrums) {
        if (!makeProductionStem("Kick", 1.00, Target::Kick, 4)) return result;
        if (!makeProductionStem("Snare", 0.94, Target::Snare, 5)) return result;
        if (!makeProductionStem("Hi_Hat_Percussion", 0.86, Target::HiHat, 6)) return result;
    }

    if (options.includeTexture) {
        CompositionReworkStem texture;
        texture.name = "Vinyl Texture";
        texture.mixGain = 0.38;
        texture.audio = makeBuffer(options.sampleRate, totalFrames);
        std::mt19937 rng(seedFor(seed, 7u));
        renderTexture(texture, options, result.arrangement, rng);
        result.stems.push_back(std::move(texture));
    }

    if (result.stems.empty()) {
        result.error = "No composition layers were rendered";
        return result;
    }
    for (auto& stem : result.stems) applyFinalTailFade(stem.audio);
    combineStems(result, options);
    if (result.mix.samples.empty()) {
        result.error = "Composition renderer returned empty audio";
        return result;
    }
    applyFinalTailFade(result.mix);
    result.quality = analyzeBeatQuality(options, result.arrangement, result.stems, result.mix);
    if (!result.quality.passed) result.error = result.quality.summary;
    return result;
}

} // namespace ventu
