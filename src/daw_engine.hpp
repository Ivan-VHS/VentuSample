#pragma once

#include "audio_suite.hpp"
#include "musical_time.hpp"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace ventu::daw {

inline constexpr std::size_t MaxTracks = 64u;
inline constexpr std::size_t MaxAudioClips = 4096u;
inline constexpr std::size_t MaxMidiClips = 4096u;
inline constexpr std::size_t MaxMidiNotes = 65536u;
inline constexpr std::size_t MaxAutomationPoints = 8192u;
inline constexpr std::uint64_t TicksPerBar = music::TicksPerQuarter * 4u;
inline constexpr std::uint64_t MaxRenderFrames = 20'000'000u;
inline constexpr std::size_t MaxEffectChainItems = 32u;

enum class TrackKind : std::uint8_t {
    Audio,
    Midi
};

enum class WavEncoding : std::uint8_t {
    Pcm16,
    Pcm24,
    Float32
};

struct AudioClip final {
    std::string id;
    std::string name;
    std::filesystem::path sourcePath;
    std::uint64_t startTick{0u};
    std::uint64_t displayLengthTicks{TicksPerBar * 4u};
    std::uint64_t sourceOffsetFrames{0u};
    std::uint64_t sourceLengthFrames{0u};
    std::uint32_t sourceSampleRate{48000u};
    std::uint64_t fadeInFrames{0u};
    std::uint64_t fadeOutFrames{0u};
    double gainDb{0.0};
};

struct MidiNote final {
    std::uint64_t startTick{0u};
    std::uint64_t durationTicks{music::TicksPerQuarter};
    std::uint8_t pitch{60u};
    std::uint8_t velocity{100u};
    std::uint8_t channel{0u};
};

struct MidiClip final {
    std::string id;
    std::string name;
    std::uint64_t startTick{0u};
    std::uint64_t lengthTicks{TicksPerBar * 4u};
    std::vector<MidiNote> notes;
};

struct AutomationPoint final {
    std::uint64_t tick{0u};
    double gainDb{0.0};
};

struct Track final {
    std::string id;
    std::string name;
    TrackKind kind{TrackKind::Audio};
    bool muted{false};
    bool solo{false};
    double gainDb{0.0};
    double pan{0.0};
    std::vector<AudioClip> audioClips;
    std::vector<MidiClip> midiClips;
    std::vector<AutomationPoint> gainAutomation;
    std::vector<AudioPluginChainItem> inserts;
};

struct Project final {
    std::string name{"Untitled"};
    music::MusicalTimeline timeline;
    std::vector<Track> tracks;
    std::vector<AudioPluginChainItem> masterInserts;
};

struct RenderReport final {
    std::uint64_t frames{0u};
    std::uint32_t sampleRate{0u};
    std::size_t renderedTracks{0u};
    std::size_t renderedAudioClips{0u};
    std::size_t renderedMidiNotes{0u};
    double peak{0.0};
    double rms{0.0};
    bool clipped{false};
};

[[nodiscard]] bool validate(const Project& project, std::string& error);
[[nodiscard]] bool renderOffline(const Project& project, AudioSuiteBuffer& output,
                                 RenderReport& report, std::string& error);
[[nodiscard]] bool writeWav(const std::filesystem::path& path,
                            const AudioSuiteBuffer& audio, WavEncoding encoding,
                            std::string& error);
[[nodiscard]] bool writeMidiFile(const Project& project,
                                 const std::filesystem::path& path,
                                 std::string& error);

} // namespace ventu::daw
