#include "daw_engine.hpp"
#include "midi_file.h"

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <algorithm>
#include <iterator>
#include <string>
#include <vector>

namespace {
void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

ventu::AudioSuiteBuffer makeTone(std::size_t frames = 48000u) {
    ventu::AudioSuiteBuffer buffer;
    buffer.sampleRate = 48000;
    buffer.left.resize(frames);
    buffer.right.resize(frames);
    for (std::size_t frame = 0u; frame < frames; ++frame) {
        const double phase = 2.0 * 3.14159265358979323846 * 220.0
            * static_cast<double>(frame) / 48000.0;
        const float sample = static_cast<float>(0.25 * std::sin(phase));
        buffer.left[frame] = sample;
        buffer.right[frame] = sample;
    }
    return buffer;
}

ventu::daw::Project makeProject(const std::filesystem::path& sourcePath) {
    ventu::daw::Project project;
    project.name = "DAW Test";
    project.timeline.sampleRate = 48000u;
    project.timeline.fallbackTempo = 120.0;
    ventu::daw::Track track;
    track.id = "audio-main";
    track.name = "Main Audio";
    track.kind = ventu::daw::TrackKind::Audio;
    ventu::daw::AudioClip clip;
    clip.id = "clip-main";
    clip.name = "Test Tone";
    clip.sourcePath = sourcePath;
    clip.startTick = 0u;
    clip.displayLengthTicks = ventu::music::TicksPerQuarter * 2u;
    clip.sourceLengthFrames = 48000u;
    clip.sourceSampleRate = 48000u;
    track.audioClips.push_back(clip);
    project.tracks.push_back(track);
    return project;
}

void testProjectValidation(const std::filesystem::path& sourcePath) {
    auto project = makeProject(sourcePath);
    std::string error;
    require(ventu::daw::validate(project, error), "a basic one-track project should validate");

    project.tracks.push_back(project.tracks.front());
    require(!ventu::daw::validate(project, error), "duplicate track IDs must be rejected");

    project = makeProject(sourcePath);
    project.tracks.front().pan = 2.0;
    require(!ventu::daw::validate(project, error), "out-of-range pan must be rejected");

    project = makeProject(sourcePath);
    project.tracks.front().audioClips.front().sourceLengthFrames = 0u;
    require(!ventu::daw::validate(project, error), "empty source regions must be rejected");

    project = makeProject(sourcePath);
    project.tracks.front().gainAutomation = {{ventu::music::TicksPerQuarter, -3.0},
                                              {ventu::music::TicksPerQuarter, -6.0}};
    require(!ventu::daw::validate(project, error), "automation points must be strictly ordered");

    project = makeProject(sourcePath);
    ventu::AudioPluginChainItem invalidInsert;
    invalidInsert.pluginId = "not-a-real-processor";
    project.tracks.front().inserts.push_back(invalidInsert);
    require(!ventu::daw::validate(project, error),
            "unknown insert processors must be rejected");

    project = makeProject(sourcePath);
    require(!ventu::audioPluginCatalog().empty(), "built-in DSP catalog must be available");
    ventu::AudioPluginChainItem boundedInsert;
    boundedInsert.pluginId = ventu::audioPluginCatalog().front().id;
    boundedInsert.parameters.amount = 1.5f;
    project.tracks.front().inserts.push_back(boundedInsert);
    require(!ventu::daw::validate(project, error),
            "out-of-range insert parameters must be rejected");

    project = makeProject(sourcePath);
    ventu::daw::Track midiTrack;
    midiTrack.id = "midi-main";
    midiTrack.name = "Piano";
    midiTrack.kind = ventu::daw::TrackKind::Midi;
    ventu::daw::MidiClip midiClip;
    midiClip.id = "piano-clip";
    midiClip.name = "Piano Phrase";
    midiClip.lengthTicks = ventu::daw::TicksPerBar;
    midiClip.notes.push_back({0u, ventu::music::TicksPerQuarter, 128u, 100u, 0u});
    midiTrack.midiClips.push_back(midiClip);
    project.tracks.push_back(midiTrack);
    require(!ventu::daw::validate(project, error), "MIDI pitches above 127 must be rejected");
}

void testOfflineRender(const std::filesystem::path& sourcePath) {
    auto project = makeProject(sourcePath);
    ventu::daw::RenderReport report;
    ventu::AudioSuiteBuffer rendered;
    std::string error;
    require(ventu::daw::renderOffline(project, rendered, report, error),
            "a valid audio arrangement should render");
    require(rendered.valid(), "render output must be a valid stereo buffer");
    require(rendered.frames() == 48000u, "one second of audio must render to 48,000 frames");
    require(report.renderedAudioClips == 1u && report.renderedTracks == 1u,
            "render receipt must count the audio clip and track");
    require(report.peak > 0.20 && report.peak < 0.30,
            "rendered tone peak must be preserved within the expected range");

    const double originalPeak = report.peak;
    project.tracks.front().gainDb = -6.0;
    ventu::AudioSuiteBuffer attenuated;
    require(ventu::daw::renderOffline(project, attenuated, report, error),
            "track gain must render");
    double attenuatedPeak = 0.0;
    for (const float sample : attenuated.left)
        attenuatedPeak = std::max(attenuatedPeak, std::abs(static_cast<double>(sample)));
    require(attenuatedPeak < 0.55 * originalPeak,
            "negative track gain must attenuate the rendered signal");

    project.tracks.front().muted = true;
    const auto previousFrameCount = attenuated.frames();
    require(!ventu::daw::renderOffline(project, attenuated, report, error),
            "a project with all tracks muted must not publish an empty render");
    require(attenuated.frames() == previousFrameCount,
            "failed render must leave the caller's previous output unchanged");
}

void testMidiSynthesisAndExport(const std::filesystem::path& sourcePath,
                                const std::filesystem::path& directory) {
    auto project = makeProject(sourcePath);
    ventu::daw::Track midiTrack;
    midiTrack.id = "midi-lead";
    midiTrack.name = "Lead";
    midiTrack.kind = ventu::daw::TrackKind::Midi;
    ventu::daw::MidiClip clip;
    clip.id = "lead-clip";
    clip.name = "Lead Phrase";
    clip.lengthTicks = ventu::daw::TicksPerBar;
    clip.notes.push_back({0u, ventu::music::TicksPerQuarter, 69u, 110u, 0u});
    clip.notes.push_back({ventu::music::TicksPerQuarter, ventu::music::TicksPerQuarter,
                          72u, 100u, 0u});
    midiTrack.midiClips.push_back(clip);
    project.tracks.push_back(midiTrack);

    ventu::AudioSuiteBuffer rendered;
    ventu::daw::RenderReport report;
    std::string error;
    require(ventu::daw::renderOffline(project, rendered, report, error),
            "MIDI notes must produce a local instrument render");
    require(report.renderedMidiNotes == 2u,
            "render receipt must count both MIDI notes");
    require(rendered.frames() > 48000u,
            "MIDI clip duration must extend the arrangement render");

    const auto midiPath = directory / "ventu-daw-test.mid";
    require(ventu::daw::writeMidiFile(project, midiPath, error),
            "MIDI arrangement export must succeed");
    std::ifstream stream(midiPath, std::ios::binary);
    const std::vector<unsigned char> bytes(
        (std::istreambuf_iterator<char>(stream)), std::istreambuf_iterator<char>());
    require(bytes.size() > 32u && bytes[0] == 'M' && bytes[1] == 'T'
            && bytes[2] == 'h' && bytes[3] == 'd',
            "MIDI export must write a Standard MIDI File header");

    std::vector<ventu_midi_event> events(64u);
    ventu_midi_summary summary{};
    require(ventu_midi_parse(bytes.data(), bytes.size(), events.data(),
                             events.size(), &summary) == 0,
            "exported MIDI must parse with the independent existing MIDI reader");
    require(summary.format == 1u && summary.track_count == 2u
            && summary.note_on_count == 2u && summary.note_off_count == 2u,
            "MIDI export must retain track layout and note boundaries");
}

void testWavEncodings(const std::filesystem::path& directory) {
    const auto source = makeTone(2048u);
    std::string error;
    for (const auto encoding : {ventu::daw::WavEncoding::Pcm16,
                                ventu::daw::WavEncoding::Pcm24,
                                ventu::daw::WavEncoding::Float32}) {
        const auto name = encoding == ventu::daw::WavEncoding::Pcm16 ? "pcm16"
            : encoding == ventu::daw::WavEncoding::Pcm24 ? "pcm24" : "float32";
        const auto path = directory / (std::string("ventu-daw-") + name + ".wav");
        require(ventu::daw::writeWav(path, source, encoding, error),
                "supported WAV encoding must export");
        ventu::AudioSuiteBuffer restored;
        require(ventu::loadWav(path, restored, error),
                "exported WAV must import with the existing WAV decoder");
        require(restored.frames() == source.frames()
                && restored.sampleRate == source.sampleRate,
                "WAV encoding must preserve sample rate and frame count");
        const float tolerance = encoding == ventu::daw::WavEncoding::Pcm16
            ? 0.00004f : encoding == ventu::daw::WavEncoding::Pcm24 ? 0.000001f : 1.0e-7f;
        require(std::abs(restored.left[100] - source.left[100]) <= tolerance,
                "WAV sample quantization must remain inside encoding tolerance");
    }
}
} // namespace

int main() {
    const auto directory = std::filesystem::temp_directory_path() / "ventu-daw-engine-tests";
    std::error_code filesystemError;
    std::filesystem::create_directories(directory, filesystemError);
    require(!filesystemError, "test directory must be created");

    const auto sourcePath = directory / "source-tone.wav";
    const auto source = makeTone();
    std::string error;
    require(ventu::savePcm16Wav(sourcePath, source, error),
            "source WAV fixture must be written");

    testProjectValidation(sourcePath);
    testOfflineRender(sourcePath);
    testMidiSynthesisAndExport(sourcePath, directory);
    testWavEncodings(directory);

    std::filesystem::remove_all(directory, filesystemError);
    std::cout << "Ventu offline DAW tests passed.\n";
    return EXIT_SUCCESS;
}
