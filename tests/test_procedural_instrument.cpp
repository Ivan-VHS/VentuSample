#include "procedural_instrument.hpp"

#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string>
#include <utility>

namespace {
void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

std::array<ventu::MidiNoteEvent, 4> phrase() {
    return {{
        {0u, 9600u, 48, 112, 1u, ventu::MidiPart::Melody},
        {12000u, 7200u, 55, 98, 1u, ventu::MidiPart::Melody},
        {24000u, 9600u, 60, 108, 1u, ventu::MidiPart::Melody},
        {36000u, 7200u, 64, 94, 1u, ventu::MidiPart::Melody}
    }};
}

void testPrepareAndBounds() {
    ventu::procedural::InstrumentEngine engine;
    std::string error;
    ventu::procedural::RenderLimits limits;
    limits.sampleRate = 16000u;
    require(!engine.prepare(limits, error), "unsupported sample rate must be rejected");
    require(!error.empty(), "prepare failure should explain the constraint");
    limits.sampleRate = 48000u;
    limits.maxFrames = 0u;
    require(!engine.prepare(limits, error), "zero render capacity must be rejected");
    limits.maxFrames = 48000u;
    limits.maxVoices = 0u;
    require(!engine.prepare(limits, error), "zero polyphony must be rejected");
    limits.maxVoices = 16u;
    require(engine.prepare(limits, error), "valid engine limits should prepare");
}

void testDeterministicPhysicalVoice() {
    ventu::procedural::InstrumentEngine engine;
    std::string error;
    const ventu::procedural::RenderLimits limits{48000u, 48000u, 16u};
    require(engine.prepare(limits, error), "engine should prepare for deterministic render");
    const auto notes = phrase();
    ventu::procedural::InstrumentGenome genome;
    genome.seed = 0x12345678u;
    genome.archetype = ventu::procedural::Archetype::LivingString;
    const auto first = engine.render(genome, notes, 48000u);
    const auto second = engine.render(genome, notes, 48000u);
    require(static_cast<bool>(first) && static_cast<bool>(second), "valid phrase should render");
    require(first.audio.samples == second.audio.samples,
            "same genome and MIDI phrase must render bit-identical stereo samples");
    require(first.audio.channels == 2 && first.audio.sampleRate == 48000,
            "procedural output must match VentuSample's stereo AudioBuffer contract");
    require(first.audio.midiNotes.size() == notes.size(),
            "MIDI note provenance must be retained in the rendered buffer");
    require(first.quality.viable && first.quality.rms > 0.001,
            "generated physical voice should pass basic signal viability checks");
    require(first.quality.peak < 0.999 && std::isfinite(first.quality.fitness),
            "rendered signal must remain bounded and receive a finite fitness score");
}

void testArchetypesAndGeneEvolution() {
    ventu::procedural::InstrumentEngine engine;
    std::string error;
    require(engine.prepare({48000u, 48000u, 16u}, error),
            "engine should prepare for archetype tests");
    const auto notes = phrase();
    ventu::procedural::InstrumentGenome stringGenome;
    stringGenome.seed = 111u;
    const auto stringAudio = engine.render(stringGenome, notes, 48000u);

    auto modalGenome = stringGenome;
    modalGenome.archetype = ventu::procedural::Archetype::ModalBody;
    const auto modalAudio = engine.render(modalGenome, notes, 48000u);
    require(static_cast<bool>(stringAudio) && static_cast<bool>(modalAudio),
            "string and modal archetypes should both render");
    require(stringAudio.audio.samples != modalAudio.audio.samples,
            "physical string and modal body archetypes must not collapse to the same signal");

    auto hybridGenome = stringGenome;
    hybridGenome.archetype = ventu::procedural::Archetype::HybridWaveguide;
    const auto hybridAudio = engine.render(hybridGenome, notes, 48000u);
    require(static_cast<bool>(hybridAudio), "hybrid waveguide archetype should render");
    require(hybridAudio.audio.samples != stringAudio.audio.samples,
            "hybrid model should add a distinct coupled modal component");

    auto analogGenome = stringGenome;
    analogGenome.archetype = ventu::procedural::Archetype::VirtualAnalog;
    const auto analogAudio = engine.render(analogGenome, notes, 48000u);
    require(static_cast<bool>(analogAudio), "virtual-analogue archetype should render");
    require(analogAudio.audio.samples != modalAudio.audio.samples,
            "PolyBLEP oscillator should produce a distinct analogue waveform");

    const auto mutatedA = ventu::procedural::InstrumentEngine::mutate(stringGenome, 0.2F, 42u);
    const auto mutatedB = ventu::procedural::InstrumentEngine::mutate(stringGenome, 0.2F, 42u);
    require(mutatedA.valid() && mutatedA.brightness == mutatedB.brightness
            && mutatedA.seed == mutatedB.seed,
            "gene mutation must be bounded and deterministic for a fixed mutation seed");
    const auto child = ventu::procedural::InstrumentEngine::crossover(
        stringGenome, modalGenome, 77u);
    require(child.valid(), "crossed genome must preserve normalized gene bounds");
}

void testInputValidation() {
    ventu::procedural::InstrumentEngine engine;
    std::string error;
    require(engine.prepare({48000u, 48000u, 8u}, error),
            "engine should prepare for input validation");
    const auto notes = phrase();
    auto invalidGenome = ventu::procedural::InstrumentGenome{};
    invalidGenome.brightness = std::numeric_limits<float>::quiet_NaN();
    require(!engine.render(invalidGenome, notes, 48000u),
            "non-finite genome values must be rejected");

    auto unsorted = phrase();
    std::swap(unsorted[0], unsorted[1]);
    require(!engine.render(ventu::procedural::InstrumentGenome{}, unsorted, 48000u),
            "unsorted MIDI events must be rejected instead of rendered ambiguously");

    auto invalidNote = phrase();
    invalidNote[0].note = 200;
    require(!engine.render(ventu::procedural::InstrumentGenome{}, invalidNote, 48000u),
            "out-of-range MIDI notes must be rejected");
    require(!engine.render(ventu::procedural::InstrumentGenome{}, notes, 48001u),
            "render requests must not exceed the prepared capacity");
}

void testEmptyAndFiniteQualityReport() {
    ventu::procedural::InstrumentEngine engine;
    std::string error;
    require(engine.prepare({44100u, 44100u, 4u}, error),
            "engine should prepare for silence test");
    const std::span<const ventu::MidiNoteEvent> noNotes;
    const auto silence = engine.render(ventu::procedural::InstrumentGenome{}, noNotes, 44100u);
    require(static_cast<bool>(silence), "empty MIDI phrase should produce valid silence");
    require(!silence.quality.viable && silence.quality.rms == 0.0,
            "silent render should be marked non-viable, not mistaken for an instrument");
    require(std::isfinite(silence.quality.fitness), "silence score must remain finite");
}
} // namespace

int main() {
    testPrepareAndBounds();
    testDeterministicPhysicalVoice();
    testArchetypesAndGeneEvolution();
    testInputValidation();
    testEmptyAndFiniteQualityReport();
    std::cout << "VentuSample procedural instrument tests passed.\n";
    return 0;
}
