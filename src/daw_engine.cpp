#include "daw_engine.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <limits>
#include <numbers>
#include <string_view>
#include <utility>
#include <vector>

namespace ventu::daw {
namespace {

constexpr std::uint32_t kMinSampleRate = 22050u;
constexpr std::uint32_t kMaxSampleRate = 96000u;
constexpr std::size_t kMaxSourceFrames = 20'000'000u;
constexpr std::size_t kMaxWavBytes = 512u * 1024u * 1024u;
constexpr std::uint32_t kMaxSmfBytes = 32u * 1024u * 1024u;

bool supportedSampleRate(std::uint32_t value) {
    return value == 22050u || value == 44100u || value == 48000u || value == 96000u;
}

bool validToken(std::string_view value, std::size_t maximum) {
    if (value.empty() || value.size() > maximum) return false;
    for (const unsigned char ch : value) {
        const bool alpha = (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z');
        const bool digit = ch >= '0' && ch <= '9';
        if (!alpha && !digit && ch != '-' && ch != '_' && ch != '.') return false;
    }
    return true;
}

bool validDisplayName(std::string_view value) {
    if (value.empty() || value.size() > 128u) return false;
    for (const unsigned char ch : value) {
        if (ch < 0x20u) return false;
    }
    return true;
}

bool finiteInRange(double value, double minimum, double maximum) {
    return std::isfinite(value) && value >= minimum && value <= maximum;
}

bool validParameters(const AudioPluginParameters& parameters) {
    const auto valid = [](float value) {
        return std::isfinite(value) && value >= 0.0f && value <= 1.0f;
    };
    return valid(parameters.amount) && valid(parameters.wet) && valid(parameters.rate)
        && valid(parameters.tone) && valid(parameters.width);
}

bool validateEffectChain(const std::vector<AudioPluginChainItem>& chain,
                         std::string& error) {
    if (chain.size() > MaxEffectChainItems) {
        error = "effect chain exceeds the supported 32-insert limit.";
        return false;
    }
    for (const auto& item : chain) {
        if (findAudioPlugin(item.pluginId) == nullptr || !validParameters(item.parameters)) {
            error = "effect chain contains an unknown processor or out-of-range parameters.";
            return false;
        }
    }
    return true;
}

bool addWouldOverflow(std::uint64_t left, std::uint64_t right) {
    return right > std::numeric_limits<std::uint64_t>::max() - left;
}

std::uint64_t framesForSource(const AudioClip& clip, std::uint32_t outputRate) {
    const long double frames = static_cast<long double>(clip.sourceLengthFrames)
        * static_cast<long double>(outputRate)
        / static_cast<long double>(clip.sourceSampleRate);
    if (frames <= 0.0L) return 0u;
    if (frames >= static_cast<long double>(std::numeric_limits<std::uint64_t>::max()))
        return std::numeric_limits<std::uint64_t>::max();
    return static_cast<std::uint64_t>(std::floor(frames + 0.5L));
}

bool tickToFrameValidated(const music::MusicalTimeline& timeline,
                          std::uint64_t tick, std::uint64_t& frame,
                          std::string& error) {
    return music::tickToFrame(timeline, tick, frame, error);
}

std::uint64_t endFrameFor(const Project& project, const Track& track,
                          std::string& error) {
    std::uint64_t endFrame = 0u;
    for (const auto& clip : track.audioClips) {
        std::uint64_t startFrame = 0u;
        if (!tickToFrameValidated(project.timeline, clip.startTick, startFrame, error))
            return 0u;
        const std::uint64_t durationFrames = framesForSource(clip, project.timeline.sampleRate);
        if (addWouldOverflow(startFrame, durationFrames)) {
            error = "audio clip end frame overflows the timeline.";
            return 0u;
        }
        endFrame = std::max(endFrame, startFrame + durationFrames);
    }
    for (const auto& clip : track.midiClips) {
        std::uint64_t clipEnd = 0u;
        if (addWouldOverflow(clip.startTick, clip.lengthTicks)
            || !tickToFrameValidated(project.timeline, clip.startTick + clip.lengthTicks,
                                     clipEnd, error)) {
            if (error.empty()) error = "MIDI clip end tick overflows the timeline.";
            return 0u;
        }
        endFrame = std::max(endFrame, clipEnd);
    }
    return endFrame;
}

double interpolationGainDb(const std::vector<AutomationPoint>& points,
                           const std::vector<std::uint64_t>& framePositions,
                           std::uint64_t frame, double fallbackDb) {
    if (points.empty()) return fallbackDb;
    if (frame < framePositions.front()) return fallbackDb;
    if (frame == framePositions.front()) return points.front().gainDb;
    for (std::size_t index = 1u; index < points.size(); ++index) {
        if (frame <= framePositions[index]) {
            const std::uint64_t leftFrame = framePositions[index - 1u];
            const std::uint64_t rightFrame = framePositions[index];
            if (rightFrame <= leftFrame) return points[index].gainDb;
            const long double amount = static_cast<long double>(frame - leftFrame)
                / static_cast<long double>(rightFrame - leftFrame);
            return points[index - 1u].gainDb
                + static_cast<double>(amount) * (points[index].gainDb - points[index - 1u].gainDb);
        }
    }
    return points.back().gainDb;
}

void mixAudioClip(const Project& project, const AudioClip& clip,
                  AudioSuiteBuffer& destination, std::string& error,
                  std::size_t& renderedClips) {
    AudioSuiteBuffer source;
    if (!loadWav(clip.sourcePath, source, error)) return;
    if (!source.valid() || static_cast<std::uint32_t>(source.sampleRate) != clip.sourceSampleRate) {
        error = "audio source metadata changed after import; re-import the clip to refresh its sample-rate and frame metadata.";
        return;
    }
    if (clip.sourceOffsetFrames > source.frames()
        || clip.sourceLengthFrames > source.frames() - static_cast<std::size_t>(clip.sourceOffsetFrames)) {
        error = "audio clip source range exceeds the current WAV asset.";
        return;
    }

    std::uint64_t startFrame = 0u;
    if (!tickToFrameValidated(project.timeline, clip.startTick, startFrame, error)) return;
    const std::uint64_t targetFrames = framesForSource(clip, project.timeline.sampleRate);
    if (targetFrames == 0u || startFrame >= destination.frames()) {
        error = "audio clip resolves to an empty or out-of-range render region.";
        return;
    }
    const std::uint64_t boundedFrames = std::min<std::uint64_t>(
        targetFrames, static_cast<std::uint64_t>(destination.frames()) - startFrame);
    const double clipGain = std::pow(10.0, clip.gainDb / 20.0);
    const long double sourceStep = static_cast<long double>(source.sampleRate)
        / static_cast<long double>(project.timeline.sampleRate);

    for (std::uint64_t offset = 0u; offset < boundedFrames; ++offset) {
        const long double sourcePosition = static_cast<long double>(clip.sourceOffsetFrames)
            + static_cast<long double>(offset) * sourceStep;
        const auto sourceIndex = static_cast<std::size_t>(sourcePosition);
        const std::size_t finalSourceIndex = static_cast<std::size_t>(
            clip.sourceOffsetFrames + clip.sourceLengthFrames - 1u);
        const std::size_t first = std::min(sourceIndex, finalSourceIndex);
        const std::size_t second = std::min(first + 1u, finalSourceIndex);
        const float fraction = static_cast<float>(std::clamp(
            sourcePosition - static_cast<long double>(first), 0.0L, 1.0L));
        float envelope = 1.0f;
        const long double sourceOffset = static_cast<long double>(offset) * sourceStep;
        if (clip.fadeInFrames > 0u && sourceOffset < static_cast<long double>(clip.fadeInFrames)) {
            envelope *= static_cast<float>(sourceOffset / static_cast<long double>(clip.fadeInFrames));
        }
        const long double sourceRemaining = static_cast<long double>(clip.sourceLengthFrames) - sourceOffset;
        if (clip.fadeOutFrames > 0u && sourceRemaining < static_cast<long double>(clip.fadeOutFrames)) {
            envelope *= static_cast<float>(std::max(0.0L, sourceRemaining)
                / static_cast<long double>(clip.fadeOutFrames));
        }

        const std::size_t destinationIndex = static_cast<std::size_t>(startFrame + offset);
        const float left = source.left[first]
            + fraction * (source.left[second] - source.left[first]);
        const float right = source.right[first]
            + fraction * (source.right[second] - source.right[first]);
        destination.left[destinationIndex] += static_cast<float>(clipGain) * envelope * left;
        destination.right[destinationIndex] += static_cast<float>(clipGain) * envelope * right;
    }
    ++renderedClips;
}

void mixMidiNote(const Project& project, const MidiClip& clip,
                 const MidiNote& note, AudioSuiteBuffer& destination,
                 std::string& error) {
    const std::uint64_t absoluteStartTick = clip.startTick + note.startTick;
    const std::uint64_t absoluteEndTick = absoluteStartTick + note.durationTicks;
    std::uint64_t startFrame = 0u;
    std::uint64_t noteOffFrame = 0u;
    if (!tickToFrameValidated(project.timeline, absoluteStartTick, startFrame, error)
        || !tickToFrameValidated(project.timeline, absoluteEndTick, noteOffFrame, error))
        return;
    if (noteOffFrame <= startFrame || startFrame >= destination.frames()) {
        error = "MIDI note resolves to an empty or out-of-range render region.";
        return;
    }

    const std::uint64_t releaseFrames = std::max<std::uint64_t>(
        1u, static_cast<std::uint64_t>(project.timeline.sampleRate) * 80u / 1000u);
    const std::uint64_t attackFrames = std::max<std::uint64_t>(
        1u, static_cast<std::uint64_t>(project.timeline.sampleRate) * 5u / 1000u);
    const std::uint64_t decayFrames = std::max<std::uint64_t>(
        1u, static_cast<std::uint64_t>(project.timeline.sampleRate) * 45u / 1000u);
    constexpr double sustain = 0.72;
    const double frequency = 440.0 * std::pow(2.0, (static_cast<double>(note.pitch) - 69.0) / 12.0);
    const double amplitude = static_cast<double>(note.velocity) / 127.0 * 0.22;
    const double sampleRate = static_cast<double>(project.timeline.sampleRate);
    const std::uint64_t renderEnd = std::min<std::uint64_t>(
        static_cast<std::uint64_t>(destination.frames()), noteOffFrame + releaseFrames);

    for (std::uint64_t frame = startFrame; frame < renderEnd; ++frame) {
        const std::uint64_t age = frame - startFrame;
        double envelope = 1.0;
        if (age < attackFrames) {
            envelope = static_cast<double>(age) / static_cast<double>(attackFrames);
        } else if (age < attackFrames + decayFrames) {
            const double decay = static_cast<double>(age - attackFrames)
                / static_cast<double>(decayFrames);
            envelope = 1.0 - (1.0 - sustain) * decay;
        } else {
            envelope = sustain;
        }
        if (frame >= noteOffFrame) {
            const double release = static_cast<double>(frame - noteOffFrame)
                / static_cast<double>(releaseFrames);
            envelope *= std::max(0.0, 1.0 - release);
        }
        const double time = static_cast<double>(age) / sampleRate;
        const double phase = 2.0 * std::numbers::pi_v<double> * frequency * time;
        const double voice = (std::sin(phase) + 0.12 * std::sin(phase * 2.0)) * amplitude * envelope;
        const auto index = static_cast<std::size_t>(frame);
        destination.left[index] += static_cast<float>(voice);
        destination.right[index] += static_cast<float>(voice);
    }
}

void writeU16(std::ostream& stream, std::uint16_t value) {
    const std::array<char, 2u> bytes{
        static_cast<char>(value & 0xffu),
        static_cast<char>((value >> 8u) & 0xffu)
    };
    stream.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
}

void writeU32(std::ostream& stream, std::uint32_t value) {
    const std::array<char, 4u> bytes{
        static_cast<char>(value & 0xffu),
        static_cast<char>((value >> 8u) & 0xffu),
        static_cast<char>((value >> 16u) & 0xffu),
        static_cast<char>((value >> 24u) & 0xffu)
    };
    stream.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
}

void appendU16(std::vector<std::uint8_t>& bytes, std::uint16_t value) {
    bytes.push_back(static_cast<std::uint8_t>((value >> 8u) & 0xffu));
    bytes.push_back(static_cast<std::uint8_t>(value & 0xffu));
}

void appendU32(std::vector<std::uint8_t>& bytes, std::uint32_t value) {
    bytes.push_back(static_cast<std::uint8_t>((value >> 24u) & 0xffu));
    bytes.push_back(static_cast<std::uint8_t>((value >> 16u) & 0xffu));
    bytes.push_back(static_cast<std::uint8_t>((value >> 8u) & 0xffu));
    bytes.push_back(static_cast<std::uint8_t>(value & 0xffu));
}

bool appendVariableLength(std::vector<std::uint8_t>& bytes, std::uint64_t value) {
    if (value > 0x0fffffffu) return false;
    std::array<std::uint8_t, 4u> encoded{};
    std::size_t count = 0u;
    encoded[count++] = static_cast<std::uint8_t>(value & 0x7fu);
    while ((value >>= 7u) != 0u) {
        encoded[count++] = static_cast<std::uint8_t>((value & 0x7fu) | 0x80u);
    }
    while (count > 0u) bytes.push_back(encoded[--count]);
    return true;
}

struct SmfEvent final {
    std::uint64_t tick{0u};
    std::uint8_t priority{0u};
    std::vector<std::uint8_t> data;
};

bool appendMetaText(std::vector<std::uint8_t>& bytes, std::uint8_t type,
                    const std::string& text) {
    const std::size_t length = std::min<std::size_t>(text.size(), 127u);
    bytes.push_back(0xffu);
    bytes.push_back(type);
    bytes.push_back(static_cast<std::uint8_t>(length));
    for (std::size_t index = 0u; index < length; ++index)
        bytes.push_back(static_cast<std::uint8_t>(text[index]));
    return true;
}

bool appendTrackChunk(std::vector<std::uint8_t>& file,
                      const std::vector<std::uint8_t>& track) {
    if (track.size() > kMaxSmfBytes || track.size() > std::numeric_limits<std::uint32_t>::max())
        return false;
    file.insert(file.end(), {'M', 'T', 'r', 'k'});
    appendU32(file, static_cast<std::uint32_t>(track.size()));
    file.insert(file.end(), track.begin(), track.end());
    return file.size() <= kMaxSmfBytes;
}

bool buildTempoTrack(const Project& project, std::vector<std::uint8_t>& bytes) {
    std::vector<SmfEvent> events;
    auto tempos = project.timeline.tempoMap;
    if (tempos.empty()) tempos.push_back({0u, project.timeline.fallbackTempo});
    for (const auto& tempo : tempos) {
        const auto micros = static_cast<std::uint32_t>(
            std::clamp(60'000'000.0 / tempo.bpm, 1.0, static_cast<double>(0xffffffu)));
        events.push_back({tempo.tick, 0u, {
            0xffu, 0x51u, 0x03u,
            static_cast<std::uint8_t>((micros >> 16u) & 0xffu),
            static_cast<std::uint8_t>((micros >> 8u) & 0xffu),
            static_cast<std::uint8_t>(micros & 0xffu)
        }});
    }
    auto meters = project.timeline.meterMap;
    if (meters.empty()) {
        meters.push_back({0u, project.timeline.fallbackNumerator,
                          project.timeline.fallbackDenominator});
    }
    for (const auto& meter : meters) {
        std::uint8_t denominatorPower = 0u;
        unsigned denominator = meter.denominator;
        while (denominator > 1u) {
            denominator >>= 1u;
            ++denominatorPower;
        }
        events.push_back({meter.tick, 1u, {
            0xffu, 0x58u, 0x04u,
            static_cast<std::uint8_t>(meter.numerator),
            denominatorPower, 24u, 8u
        }});
    }
    std::stable_sort(events.begin(), events.end(), [](const SmfEvent& left, const SmfEvent& right) {
        if (left.tick != right.tick) return left.tick < right.tick;
        return left.priority < right.priority;
    });

    std::uint64_t previousTick = 0u;
    for (const auto& event : events) {
        if (!appendVariableLength(bytes, event.tick - previousTick)) return false;
        bytes.insert(bytes.end(), event.data.begin(), event.data.end());
        previousTick = event.tick;
    }
    bytes.insert(bytes.end(), {0x00u, 0xffu, 0x2fu, 0x00u});
    return bytes.size() <= kMaxSmfBytes;
}

bool buildMidiTrack(const Track& source, std::vector<std::uint8_t>& bytes) {
    appendMetaText(bytes, 0x03u, source.name);
    std::vector<SmfEvent> events;
    for (const auto& clip : source.midiClips) {
        for (const auto& note : clip.notes) {
            const std::uint64_t noteOn = clip.startTick + note.startTick;
            const std::uint64_t noteOff = noteOn + note.durationTicks;
            events.push_back({noteOn, 1u, {
                static_cast<std::uint8_t>(0x90u | note.channel),
                note.pitch, note.velocity
            }});
            events.push_back({noteOff, 0u, {
                static_cast<std::uint8_t>(0x80u | note.channel),
                note.pitch, 0u
            }});
        }
    }
    std::stable_sort(events.begin(), events.end(), [](const SmfEvent& left, const SmfEvent& right) {
        if (left.tick != right.tick) return left.tick < right.tick;
        return left.priority < right.priority;
    });
    std::uint64_t previousTick = 0u;
    for (const auto& event : events) {
        if (!appendVariableLength(bytes, event.tick - previousTick)) return false;
        bytes.insert(bytes.end(), event.data.begin(), event.data.end());
        previousTick = event.tick;
        if (bytes.size() > kMaxSmfBytes) return false;
    }
    bytes.insert(bytes.end(), {0x00u, 0xffu, 0x2fu, 0x00u});
    return bytes.size() <= kMaxSmfBytes;
}

} // namespace

bool validate(const Project& project, std::string& error) {
    error.clear();
    if (!validDisplayName(project.name)) {
        error = "project name must contain 1–128 visible characters.";
        return false;
    }
    if (!supportedSampleRate(project.timeline.sampleRate)
        || !finiteInRange(project.timeline.fallbackTempo, 30.0, 300.0)) {
        error = "project sample rate or fallback tempo is outside the supported range.";
        return false;
    }
    if (!finiteInRange(static_cast<double>(project.timeline.fallbackNumerator), 1.0, 32.0)
        || !finiteInRange(static_cast<double>(project.timeline.fallbackDenominator), 1.0, 32.0)) {
        error = "project time signature is outside the supported range.";
        return false;
    }
    if (!music::validate(project.timeline, error)) return false;
    if (project.tracks.size() > MaxTracks) {
        error = "project exceeds the 64-track limit.";
        return false;
    }
    if (!validateEffectChain(project.masterInserts, error)) return false;

    std::vector<std::string> trackIds;
    trackIds.reserve(project.tracks.size());
    std::size_t audioClipCount = 0u;
    std::size_t midiClipCount = 0u;
    std::size_t midiNoteCount = 0u;
    std::size_t automationCount = 0u;

    for (const auto& track : project.tracks) {
        if (!validToken(track.id, 64u) || !validDisplayName(track.name)
            || !finiteInRange(track.gainDb, -60.0, 12.0)
            || !finiteInRange(track.pan, -1.0, 1.0)) {
            error = "track identity, display name, gain or pan is invalid.";
            return false;
        }
        if (std::find(trackIds.begin(), trackIds.end(), track.id) != trackIds.end()) {
            error = "track IDs must be unique within a project.";
            return false;
        }
        trackIds.push_back(track.id);
        if (!validateEffectChain(track.inserts, error)) return false;

        if (track.kind == TrackKind::Audio) {
            if (!track.midiClips.empty()) {
                error = "audio tracks cannot contain MIDI clips.";
                return false;
            }
        } else if (track.kind == TrackKind::Midi) {
            if (!track.audioClips.empty()) {
                error = "MIDI tracks cannot contain audio clips.";
                return false;
            }
        } else {
            error = "track type is unsupported.";
            return false;
        }

        audioClipCount += track.audioClips.size();
        midiClipCount += track.midiClips.size();
        automationCount += track.gainAutomation.size();
        if (audioClipCount > MaxAudioClips || midiClipCount > MaxMidiClips
            || automationCount > MaxAutomationPoints) {
            error = "project exceeds an audio clip, MIDI clip or automation point limit.";
            return false;
        }

        for (const auto& clip : track.audioClips) {
            if (!validToken(clip.id, 64u) || !validDisplayName(clip.name)
                || clip.sourcePath.empty() || !supportedSampleRate(clip.sourceSampleRate)
                || clip.sourceLengthFrames == 0u || clip.sourceLengthFrames > kMaxSourceFrames
                || clip.sourceOffsetFrames > std::numeric_limits<std::uint64_t>::max() - clip.sourceLengthFrames
                || clip.startTick >= music::MaxTimelineTicks || clip.displayLengthTicks == 0u
                || addWouldOverflow(clip.startTick, clip.displayLengthTicks)
                || clip.startTick + clip.displayLengthTicks > music::MaxTimelineTicks
                || clip.fadeInFrames > clip.sourceLengthFrames
                || clip.fadeOutFrames > clip.sourceLengthFrames
                || !finiteInRange(clip.gainDb, -60.0, 12.0)) {
                error = "audio clip identity, source range, timing, fade or gain is invalid.";
                return false;
            }
        }

        for (const auto& clip : track.midiClips) {
            if (!validToken(clip.id, 64u) || !validDisplayName(clip.name)
                || clip.startTick >= music::MaxTimelineTicks || clip.lengthTicks == 0u
                || addWouldOverflow(clip.startTick, clip.lengthTicks)
                || clip.startTick + clip.lengthTicks > music::MaxTimelineTicks
                || clip.notes.size() > MaxMidiNotes) {
                error = "MIDI clip identity, timing or note count is invalid.";
                return false;
            }
            midiNoteCount += clip.notes.size();
            if (midiNoteCount > MaxMidiNotes) {
                error = "project exceeds the 65,536 MIDI-note limit.";
                return false;
            }
            for (const auto& note : clip.notes) {
                if (note.durationTicks == 0u || addWouldOverflow(note.startTick, note.durationTicks)
                    || note.startTick + note.durationTicks > clip.lengthTicks
                    || note.pitch > 127u || note.velocity == 0u || note.velocity > 127u
                    || note.channel > 15u) {
                    error = "MIDI note timing, pitch, velocity or channel is invalid.";
                    return false;
                }
            }
        }

        std::uint64_t previousTick = 0u;
        bool firstPoint = true;
        for (const auto& point : track.gainAutomation) {
            if (point.tick >= music::MaxTimelineTicks
                || !finiteInRange(point.gainDb, -60.0, 12.0)
                || (!firstPoint && point.tick <= previousTick)) {
                error = "gain automation points must be bounded and strictly time-ordered.";
                return false;
            }
            previousTick = point.tick;
            firstPoint = false;
        }
    }
    return true;
}

bool renderOffline(const Project& project, AudioSuiteBuffer& output,
                   RenderReport& report, std::string& error) {
    if (!validate(project, error)) return false;

    bool anySolo = false;
    std::uint64_t renderFrames = 0u;
    for (const auto& track : project.tracks) {
        anySolo = anySolo || track.solo;
        if (!track.muted) {
            const std::uint64_t trackEnd = endFrameFor(project, track, error);
            if (!error.empty()) return false;
            renderFrames = std::max(renderFrames, trackEnd);
        }
    }
    if (anySolo) {
        renderFrames = 0u;
        for (const auto& track : project.tracks) {
            if (!track.solo || track.muted) continue;
            renderFrames = std::max(renderFrames, endFrameFor(project, track, error));
            if (!error.empty()) return false;
        }
    }
    if (renderFrames == 0u || renderFrames > MaxRenderFrames) {
        error = "project render is empty or exceeds the 20,000,000-frame safety limit.";
        return false;
    }

    AudioSuiteBuffer mixed;
    mixed.sampleRate = static_cast<int>(project.timeline.sampleRate);
    mixed.left.assign(static_cast<std::size_t>(renderFrames), 0.0f);
    mixed.right.assign(static_cast<std::size_t>(renderFrames), 0.0f);
    RenderReport nextReport;
    nextReport.frames = renderFrames;
    nextReport.sampleRate = project.timeline.sampleRate;

    for (const auto& track : project.tracks) {
        if (track.muted || (anySolo && !track.solo)) continue;
        AudioSuiteBuffer trackBuffer;
        trackBuffer.sampleRate = mixed.sampleRate;
        trackBuffer.left.assign(mixed.frames(), 0.0f);
        trackBuffer.right.assign(mixed.frames(), 0.0f);

        for (const auto& clip : track.audioClips) {
            mixAudioClip(project, clip, trackBuffer, error, nextReport.renderedAudioClips);
            if (!error.empty()) return false;
        }
        for (const auto& clip : track.midiClips) {
            for (const auto& note : clip.notes) {
                mixMidiNote(project, clip, note, trackBuffer, error);
                if (!error.empty()) return false;
                ++nextReport.renderedMidiNotes;
            }
        }

        if (!track.inserts.empty() && !processAudioChain(trackBuffer, track.inserts, error))
            return false;

        std::vector<std::uint64_t> automationFrames;
        automationFrames.reserve(track.gainAutomation.size());
        for (const auto& point : track.gainAutomation) {
            std::uint64_t frame = 0u;
            if (!tickToFrameValidated(project.timeline, point.tick, frame, error)) return false;
            automationFrames.push_back(frame);
        }

        const double leftPan = track.pan > 0.0
            ? std::cos(track.pan * std::numbers::pi_v<double> / 2.0) : 1.0;
        const double rightPan = track.pan < 0.0
            ? std::cos(-track.pan * std::numbers::pi_v<double> / 2.0) : 1.0;
        for (std::size_t frame = 0u; frame < mixed.frames(); ++frame) {
            const double gainDb = interpolationGainDb(track.gainAutomation, automationFrames,
                static_cast<std::uint64_t>(frame), track.gainDb);
            const float gain = static_cast<float>(std::pow(10.0, gainDb / 20.0));
            mixed.left[frame] += trackBuffer.left[frame] * gain * static_cast<float>(leftPan);
            mixed.right[frame] += trackBuffer.right[frame] * gain * static_cast<float>(rightPan);
        }
        ++nextReport.renderedTracks;
    }

    if (!project.masterInserts.empty()
        && !processAudioChain(mixed, project.masterInserts, error)) return false;

    double sumSquares = 0.0;
    double peak = 0.0;
    for (std::size_t frame = 0u; frame < mixed.frames(); ++frame) {
        const double left = mixed.left[frame];
        const double right = mixed.right[frame];
        if (!std::isfinite(left) || !std::isfinite(right)) {
            error = "offline render produced a non-finite sample; output was discarded.";
            return false;
        }
        peak = std::max(peak, std::max(std::abs(left), std::abs(right)));
        sumSquares += left * left + right * right;
    }
    const double sampleCount = static_cast<double>(mixed.frames()) * 2.0;
    nextReport.peak = peak;
    nextReport.rms = std::sqrt(sumSquares / sampleCount);
    nextReport.clipped = peak > 1.0;
    output = std::move(mixed);
    report = nextReport;
    error.clear();
    return true;
}

bool writeWav(const std::filesystem::path& path, const AudioSuiteBuffer& audio,
              WavEncoding encoding, std::string& error) {
    error.clear();
    if (!audio.valid() || audio.sampleRate < static_cast<int>(kMinSampleRate)
        || audio.sampleRate > static_cast<int>(kMaxSampleRate) || path.empty()) {
        error = "WAV export requires a valid stereo buffer, supported sample rate and output path.";
        return false;
    }

    const std::uint16_t bitsPerSample = encoding == WavEncoding::Pcm16 ? 16u
        : encoding == WavEncoding::Pcm24 ? 24u : 32u;
    const std::uint16_t bytesPerSample = static_cast<std::uint16_t>(bitsPerSample / 8u);
    const std::uint64_t dataBytes = static_cast<std::uint64_t>(audio.frames())
        * 2u * bytesPerSample;
    if (dataBytes > std::numeric_limits<std::uint32_t>::max() - 36u
        || dataBytes > kMaxWavBytes) {
        error = "WAV export exceeds the bounded RIFF file-size limit.";
        return false;
    }
    const std::uint32_t byteRate = static_cast<std::uint32_t>(audio.sampleRate)
        * 2u * bytesPerSample;
    const std::uint16_t blockAlign = static_cast<std::uint16_t>(2u * bytesPerSample);

    std::ofstream stream(path, std::ios::binary | std::ios::trunc);
    if (!stream) {
        error = "could not open the WAV destination for writing.";
        return false;
    }
    stream.write("RIFF", 4);
    writeU32(stream, static_cast<std::uint32_t>(36u + dataBytes));
    stream.write("WAVEfmt ", 8);
    writeU32(stream, 16u);
    writeU16(stream, encoding == WavEncoding::Float32 ? 3u : 1u);
    writeU16(stream, 2u);
    writeU32(stream, static_cast<std::uint32_t>(audio.sampleRate));
    writeU32(stream, byteRate);
    writeU16(stream, blockAlign);
    writeU16(stream, bitsPerSample);
    stream.write("data", 4);
    writeU32(stream, static_cast<std::uint32_t>(dataBytes));

    for (std::size_t frame = 0u; frame < audio.frames(); ++frame) {
        for (const float sample : {audio.left[frame], audio.right[frame]}) {
            if (!std::isfinite(sample)) {
                error = "WAV export rejected a non-finite sample.";
                stream.close();
                std::error_code removeError;
                std::filesystem::remove(path, removeError);
                return false;
            }
            const double bounded = std::clamp(static_cast<double>(sample), -1.0, 1.0);
            if (encoding == WavEncoding::Pcm16) {
                const auto value = static_cast<std::int16_t>(std::lrint(bounded * 32767.0));
                writeU16(stream, std::bit_cast<std::uint16_t>(value));
            } else if (encoding == WavEncoding::Pcm24) {
                const auto value = static_cast<std::int32_t>(std::lrint(bounded * 8388607.0));
                const std::uint32_t bits = std::bit_cast<std::uint32_t>(value);
                const std::array<char, 3u> bytes{
                    static_cast<char>(bits & 0xffu),
                    static_cast<char>((bits >> 8u) & 0xffu),
                    static_cast<char>((bits >> 16u) & 0xffu)
                };
                stream.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
            } else {
                writeU32(stream, std::bit_cast<std::uint32_t>(sample));
            }
        }
    }
    if (!stream) {
        error = "WAV export failed while writing sample data.";
        stream.close();
        std::error_code removeError;
        std::filesystem::remove(path, removeError);
        return false;
    }
    error.clear();
    return true;
}

bool writeMidiFile(const Project& project, const std::filesystem::path& path,
                   std::string& error) {
    if (!validate(project, error)) return false;
    if (path.empty()) {
        error = "MIDI export requires an output path.";
        return false;
    }
    std::vector<const Track*> midiTracks;
    for (const auto& track : project.tracks) {
        if (track.kind == TrackKind::Midi) midiTracks.push_back(&track);
    }
    if (midiTracks.empty()) {
        error = "project has no MIDI tracks to export.";
        return false;
    }
    if (midiTracks.size() + 1u > 256u) {
        error = "MIDI export exceeds the Standard MIDI File track limit.";
        return false;
    }

    std::vector<std::uint8_t> file;
    file.reserve(1024u);
    file.insert(file.end(), {'M', 'T', 'h', 'd'});
    appendU32(file, 6u);
    appendU16(file, 1u);
    appendU16(file, static_cast<std::uint16_t>(midiTracks.size() + 1u));
    appendU16(file, static_cast<std::uint16_t>(music::TicksPerQuarter));

    std::vector<std::uint8_t> tempoTrack;
    if (!buildTempoTrack(project, tempoTrack) || !appendTrackChunk(file, tempoTrack)) {
        error = "MIDI tempo and meter track exceeds the supported file bound.";
        return false;
    }
    for (const Track* track : midiTracks) {
        std::vector<std::uint8_t> trackBytes;
        if (!buildMidiTrack(*track, trackBytes) || !appendTrackChunk(file, trackBytes)) {
            error = "MIDI note track exceeds the supported file bound.";
            return false;
        }
    }
    if (file.size() > kMaxSmfBytes) {
        error = "MIDI export exceeds the 32 MiB file-size limit.";
        return false;
    }

    std::ofstream stream(path, std::ios::binary | std::ios::trunc);
    if (!stream) {
        error = "could not open the MIDI destination for writing.";
        return false;
    }
    stream.write(reinterpret_cast<const char*>(file.data()),
                 static_cast<std::streamsize>(file.size()));
    if (!stream) {
        error = "MIDI export failed while writing the file.";
        return false;
    }
    error.clear();
    return true;
}

} // namespace ventu::daw
