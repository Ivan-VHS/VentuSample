#include "composition_rework.hpp"

#include <algorithm>
#include <array>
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
    const auto stemHasPart = [](const ventu::CompositionReworkStem& stem,
                                ventu::MidiPart part) {
        return std::any_of(stem.audio.midiNotes.begin(), stem.audio.midiNotes.end(),
            [part](const ventu::MidiNoteEvent& note) { return note.part == part; });
    };
    require(stemHasPart(first.stems[1], ventu::MidiPart::Melody) &&
            stemHasPart(first.stems[2], ventu::MidiPart::Bass) &&
            stemHasPart(first.stems[3], ventu::MidiPart::Drums) &&
            stemHasPart(first.stems[4], ventu::MidiPart::Drums) &&
            stemHasPart(first.stems[5], ventu::MidiPart::Drums),
            "MIDI events must stay attached to their independently editable musical stems");
    std::array<bool, 128> bassPitchPresent{};
    for (const auto& note : first.stems[2].audio.midiNotes) {
        if (note.part == ventu::MidiPart::Bass && note.note >= 0 && note.note < 128)
            bassPitchPresent[static_cast<std::size_t>(note.note)] = true;
    }
    const auto distinctBassPitches = static_cast<std::size_t>(
        std::count(bassPitchPresent.begin(), bassPitchPresent.end(), true));
    require(distinctBassPitches >= 4u,
            "bass must follow the harmonic progression instead of holding one pitch for the whole beat");
    require(first.arrangement.size() >= 5u,
            "8-bar render should contain named composition sections");

    require(first.quality.analyzed && first.quality.passed,
            "the integrated Beat Quality Control gate should pass a valid composition");
    require(first.quality.timelineAligned && first.quality.requiredStemsPresent &&
            first.quality.eventDurationsValid && first.quality.audioRegionsQualityValid &&
            first.quality.signalQualityValid,
            "BQC should verify the shared timeline, required roles, PCM regions and signal quality");
    const auto expectedTrackFrames = static_cast<std::size_t>(std::llround(
        (static_cast<double>(options.bars * 4) * 60.0 / options.bpm +
         options.renderTailSeconds) * options.sampleRate));
    require(first.quality.expectedFrames == expectedTrackFrames &&
            first.quality.renderedFrames == expectedTrackFrames &&
            first.mix.frames() == expectedTrackFrames,
            "all stems and master must include the same musical form plus the complete release tail");
    require(first.quality.stems.size() == first.stems.size(),
            "BQC should measure every exported stem independently");
    for (const auto& stem : first.stems) {
        require(!stem.audio.audioRegions.empty(),
                "each rendered instrument stem should expose exact PCM event regions");
        require(std::all_of(stem.audio.audioRegions.begin(), stem.audio.audioRegions.end(),
            [&stem](const ventu::AudioRegionEvent& region) {
                return region.durationFrames > 0u &&
                    region.frame < stem.audio.frames() &&
                    region.durationFrames <= stem.audio.frames() - region.frame &&
                    region.requestedDurationFrames == region.durationFrames;
            }), "each per-sound PCM region must stay within its complete track timeline");
        const auto quality = std::find_if(first.quality.stems.begin(), first.quality.stems.end(),
            [&stem](const ventu::BeatStemQualityReport& report) { return report.name == stem.name; });
        require(quality != first.quality.stems.end() &&
                quality->audioRegionsQualityPassed &&
                quality->audioRegionsPassed == quality->audioRegionCount &&
                quality->audioRegionsFailed == 0u,
                "every individual sound region must pass PCM integrity checks");
    }
    require(!first.quality.productionReady,
            "22.05 kHz output must be marked preview-only, not Hi-Fi production-ready");
    require(first.mix.samples.back() == 0.0F,
            "the final master sample should be faded to zero to prevent an export click");

    auto shortenedStems = first.stems;
    shortenedStems.front().audio.samples.resize(
        shortenedStems.front().audio.samples.size() - 2u);
    const auto misaligned = ventu::analyzeBeatQuality(
        options, first.arrangement, shortenedStems, first.mix);
    require(!misaligned.passed && !misaligned.timelineAligned,
            "BQC must reject a stem whose duration differs from the master");
    require(std::any_of(misaligned.issues.begin(), misaligned.issues.end(),
        [](const ventu::BeatQualityIssue& issue) {
            return issue.code == "beat.stem.timeline_mismatch";
        }), "a duration mismatch must have a stable diagnostic code");

    auto missingKick = first.stems;
    missingKick.erase(std::remove_if(missingKick.begin(), missingKick.end(),
        [](const ventu::CompositionReworkStem& stem) { return stem.name == "Kick"; }),
        missingKick.end());
    const auto incomplete = ventu::analyzeBeatQuality(
        options, first.arrangement, missingKick, first.mix);
    require(!incomplete.passed && !incomplete.requiredStemsPresent,
            "BQC must reject a beat with a missing required instrument stem");

    auto invalidEvents = first.stems;
    auto eventStem = std::find_if(invalidEvents.begin(), invalidEvents.end(),
        [](const ventu::CompositionReworkStem& stem) { return !stem.audio.midiNotes.empty(); });
    require(eventStem != invalidEvents.end(), "fixture should contain MIDI note durations");
    eventStem->audio.midiNotes.front().durationFrames = eventStem->audio.frames() + 1u;
    const auto badDuration = ventu::analyzeBeatQuality(
        options, first.arrangement, invalidEvents, first.mix);
    require(!badDuration.passed && !badDuration.eventDurationsValid,
            "BQC must reject a MIDI event that runs past the end of its track");

    auto invalidRegions = first.stems;
    auto regionStem = std::find_if(invalidRegions.begin(), invalidRegions.end(),
        [](const ventu::CompositionReworkStem& stem) { return !stem.audio.audioRegions.empty(); });
    require(regionStem != invalidRegions.end(), "fixture should contain exact PCM sound regions");
    regionStem->audio.audioRegions.front().durationFrames = regionStem->audio.frames() + 1u;
    const auto badRegion = ventu::analyzeBeatQuality(
        options, first.arrangement, invalidRegions, first.mix);
    require(!badRegion.passed && !badRegion.eventDurationsValid,
            "BQC must reject a rendered PCM sound whose region runs beyond the track");

    auto truncatedSound = first.stems;
    auto truncatedStem = std::find_if(truncatedSound.begin(), truncatedSound.end(),
        [](const ventu::CompositionReworkStem& stem) { return !stem.audio.audioRegions.empty(); });
    require(truncatedStem != truncatedSound.end(), "fixture should contain renderable PCM sounds");
    ++truncatedStem->audio.audioRegions.front().requestedDurationFrames;
    const auto truncatedReport = ventu::analyzeBeatQuality(
        options, first.arrangement, truncatedSound, first.mix);
    require(!truncatedReport.passed && !truncatedReport.eventDurationsValid,
            "BQC must reject a sound whose intended release was cut by a section or track boundary");

    auto clippedSound = first.stems;
    auto clippedStem = std::find_if(clippedSound.begin(), clippedSound.end(),
        [](const ventu::CompositionReworkStem& stem) { return !stem.audio.audioRegions.empty(); });
    require(clippedStem != clippedSound.end(), "fixture should contain individual PCM sounds");
    const std::size_t clippedSample = clippedStem->audio.audioRegions.front().frame * 2u;
    clippedStem->audio.samples[clippedSample] = 1.0F;
    const auto badSoundQuality = ventu::analyzeBeatQuality(
        options, first.arrangement, clippedSound, first.mix);
    require(!badSoundQuality.passed && !badSoundQuality.audioRegionsQualityValid,
            "BQC must reject clipping inside an individual rendered sound even when stem timing is valid");
    require(std::any_of(badSoundQuality.issues.begin(), badSoundQuality.issues.end(),
        [](const ventu::BeatQualityIssue& issue) {
            return issue.code == "beat.audio_region.quality_failed";
        }), "individual sound failures must expose a stable diagnostic code");

    auto productionOptions = options;
    productionOptions.bars = 4;
    productionOptions.sampleRate = 44100;
    productionOptions.exportSampleFormat = ventu::WavSampleFormat::Pcm24;
    const auto productionRender = ventu::renderCompositionRework(productionOptions);
    require(static_cast<bool>(productionRender) && productionRender.quality.productionReady,
            "44.1 kHz PCM24 composition should pass the Hi-Fi production profile");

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
    const std::size_t hookStartA = static_cast<std::size_t>(std::llround(
        16.0 * 4.0 * 60.0 * fullBeatOptions.sampleRate / fullBeatOptions.bpm));
    const std::size_t hookStartB = static_cast<std::size_t>(std::llround(
        32.0 * 4.0 * 60.0 * fullBeatOptions.sampleRate / fullBeatOptions.bpm));
    const std::size_t phraseFrames = static_cast<std::size_t>(std::ceil(
        8.0 * 4.0 * 60.0 * fullBeatOptions.sampleRate / fullBeatOptions.bpm));
    const auto& motif = fullBeat.stems[1].audio.samples;
    const auto hookA = motif.begin() + static_cast<std::ptrdiff_t>(hookStartA * 2u);
    const auto hookB = motif.begin() + static_cast<std::ptrdiff_t>(hookStartB * 2u);
    require(std::equal(hookA, hookA + static_cast<std::ptrdiff_t>(phraseFrames * 2u), hookB),
            "main and final hook should reuse the same recognisable musical motif");
    const std::size_t verseAStart = static_cast<std::size_t>(std::llround(
        4.0 * 4.0 * 60.0 * fullBeatOptions.sampleRate / fullBeatOptions.bpm));
    const std::size_t verseBStart = static_cast<std::size_t>(std::llround(
        24.0 * 4.0 * 60.0 * fullBeatOptions.sampleRate / fullBeatOptions.bpm));
    const auto verseA = motif.begin() + static_cast<std::ptrdiff_t>(verseAStart * 2u);
    const auto verseB = motif.begin() + static_cast<std::ptrdiff_t>(verseBStart * 2u);
    require(!std::equal(verseA, verseA + static_cast<std::ptrdiff_t>(phraseFrames * 2u), verseB),
            "second verse must develop instead of duplicating the first verse");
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

    auto fxOnly = options;
    fxOnly.bars = 48;
    fxOnly.includeDrums = false;
    fxOnly.includeBass = false;
    fxOnly.includeChords = false;
    fxOnly.includeLead = false;
    require(!ventu::validateCompositionRework(fxOnly).empty(),
            "a 48-bar full beat must reject a texture/FX-only arrangement");

    auto missingRhythm = options;
    missingRhythm.bars = 48;
    missingRhythm.includeDrums = false;
    require(!ventu::validateCompositionRework(missingRhythm).empty(),
            "a full beat must not be accepted without a drum arrangement");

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
