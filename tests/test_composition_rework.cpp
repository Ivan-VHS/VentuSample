#include "composition_rework.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>

namespace {
void require(bool condition, const std::string& message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

double bufferRms(const ventu::AudioBuffer& audio) {
    if (audio.samples.empty()) return 0.0;
    long double sum = 0.0L;
    for (float sample : audio.samples) {
        const long double value = static_cast<long double>(sample);
        sum += value * value;
    }
    return std::sqrt(static_cast<double>(sum / audio.samples.size()));
}

double sectionRms(const ventu::AudioBuffer& audio, std::size_t first, std::size_t count) {
    if (audio.channels != 2 || first >= audio.frames() || count == 0u) return 0.0;
    const std::size_t end = std::min(audio.frames(), first + count);
    long double sum = 0.0L;
    std::size_t samples = 0u;
    for (std::size_t frame = first; frame < end; ++frame) {
        const std::size_t index = frame * 2u;
        sum += static_cast<long double>(audio.samples[index]) * audio.samples[index];
        sum += static_cast<long double>(audio.samples[index + 1u]) * audio.samples[index + 1u];
        samples += 2u;
    }
    return samples == 0u ? 0.0 : std::sqrt(static_cast<double>(sum / samples));
}
}

int main() {
    ventu::CompositionReworkOptions defaults;
    require(defaults.bars == 48,
            "the composition composer should default to a full 48-bar beat");

    ventu::CompositionReworkOptions options;
    options.bpm = 93;
    options.bars = 8;
    options.sampleRate = 22050;
    options.seed = 884422u;
    const auto first = ventu::renderCompositionRework(options);
    const auto repeat = ventu::renderCompositionRework(options);
    require(static_cast<bool>(first), "composition render should succeed");
    require(first.mix.samples == repeat.mix.samples,
            "same options and seed should produce byte-stable float samples");
    require(first.mix.frames() > static_cast<std::size_t>(options.sampleRate * 15),
            "an 8-bar sample should be a musical phrase, not a one-shot");
    require(first.stems.size() == 7u,
            "default render should expose harmony, motif, bass, kick, snare, hats and texture stems");
    require(first.stems[3].name == "Kick" &&
            first.stems[4].name == "Snare" &&
            first.stems[5].name == "Hi_Hat_Percussion",
            "kick, snare and hi-hat must be independently editable stems");
    for (const auto& stem : first.stems) {
        require(stem.audio.frames() == first.mix.frames(),
                "every stem must share the full arrangement timeline");
        require(bufferRms(stem.audio) > 0.0001,
                "every enabled musical stem must contain real audio, not an empty placeholder");
    }
    require(first.arrangement.size() >= 5u,
            "8-bar render should contain named composition sections");

    bool hasMelody = false;
    bool hasBass = false;
    bool hasDrums = false;
    for (const auto& note : first.mix.midiNotes) {
        hasMelody = hasMelody || note.part == ventu::MidiPart::Melody;
        hasBass = hasBass || note.part == ventu::MidiPart::Bass;
        hasDrums = hasDrums || note.part == ventu::MidiPart::Drums;
    }
    require(hasMelody && hasBass && hasDrums,
            "composition MIDI should contain melody, bass and drum parts");
    require(!first.mix.eventFrames.empty(), "composition should expose its musical onset grid");

    double peak = 0.0;
    for (float sample : first.mix.samples) {
        require(std::isfinite(static_cast<double>(sample)), "mix must not contain NaN or infinity");
        peak = std::max(peak, std::abs(static_cast<double>(sample)));
    }
    require(peak <= 0.96, "mix bus must preserve headroom");

    const std::size_t barFrames = first.mix.frames() / 8u;
    const double introRms = sectionRms(first.mix, 0u, barFrames);
    const double hookRms = sectionRms(first.mix, barFrames * 5u, barFrames);
    require(hookRms > introRms * 0.55,
            "hook should have enough musical energy to read as a developed section");

    ventu::AudioBuffer source;
    source.sampleRate = 22050;
    source.channels = 2;
    source.samples.resize(22050u * 8u * 2u);
    for (std::size_t frame = 0u; frame < source.frames(); ++frame) {
        const double time = static_cast<double>(frame) / 22050.0;
        const float sample = static_cast<float>(
            0.24 * std::sin(2.0 * 3.141592653589793 * 220.0 * time));
        source.samples[frame * 2u] = sample;
        source.samples[frame * 2u + 1u] = sample;
    }
    const auto reworked = ventu::renderCompositionRework(options, &source);
    require(static_cast<bool>(reworked), "composition with a source recording should render");
    require(reworked.stems.size() == 8u && reworked.stems.front().name == "Source Rework",
            "provided source should become its own reworked musical stem ahead of seven core stems");
    require(reworked.mix.samples != first.mix.samples,
            "source composition must audibly alter the final render");

    auto fullBeatOptions = options;
    fullBeatOptions.bars = 48;
    fullBeatOptions.sampleRate = 22050;
    fullBeatOptions.seed = 884423u;
    const auto fullBeat = ventu::renderCompositionRework(fullBeatOptions);
    require(static_cast<bool>(fullBeat),
            "the renderer should create a complete 48-bar instrumental beat");
    require(fullBeat.mix.frames() > static_cast<std::size_t>(fullBeatOptions.sampleRate * 120),
            "a 48-bar beat at 93 BPM must exceed two minutes, not behave like a one-shot");
    require(fullBeat.arrangement.size() == 8u,
            "the full beat must contain intro, two verses, builds, hooks, bridge and outro");
    require(fullBeat.stems.size() == 7u,
            "the full beat must export seven independent core stems");
    const std::size_t fullBarFrames = fullBeat.mix.frames() / 48u;
    const double fullIntro = sectionRms(fullBeat.mix, 0u, fullBarFrames * 4u);
    const double fullHook = sectionRms(fullBeat.mix, fullBarFrames * 16u, fullBarFrames * 8u);
    const double fullBreak = sectionRms(fullBeat.mix, fullBarFrames * 40u, fullBarFrames * 4u);
    require(fullHook > fullIntro * 0.65,
            "main hook should have a materially stronger musical presence than the intro");
    require(fullBreak < fullHook,
            "bridge break should make a perceptible dynamic drop before the ending");

    auto invalid = options;
    invalid.bars = 12;
    require(!ventu::validateCompositionRework(invalid).empty(),
            "unsupported composition lengths should fail validation");
    invalid = options;
    invalid.bpm = 20;
    require(!ventu::renderCompositionRework(invalid),
            "unsafe tempo should fail closed before allocating audio");

    auto minimal = options;
    minimal.includeDrums = false;
    minimal.includeBass = false;
    minimal.includeChords = false;
    minimal.includeLead = false;
    minimal.includeTexture = false;
    require(!ventu::renderCompositionRework(minimal),
            "empty layer selection should be rejected");

    std::cout << "composition rework tests passed\n";
    return EXIT_SUCCESS;
}
