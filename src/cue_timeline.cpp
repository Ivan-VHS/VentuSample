#include "cue_timeline.hpp"

#include <limits>
#include <unordered_set>

namespace ventu::cinema {
namespace {

constexpr std::uint32_t kMinimumBpmMilli = 30000u;
constexpr std::uint32_t kMaximumBpmMilli = 300000u;
constexpr std::uint32_t kMinimumSampleRate = 8000u;
constexpr std::uint32_t kMaximumSampleRate = 192000u;
constexpr std::uint32_t kMaximumDurationMs = 30000u;
constexpr std::uint64_t kQ16One = 65536u;
constexpr std::uint64_t kFramesPerMinuteNumerator = 60u * 1000u;
constexpr std::uint64_t kMaximumBeatQ16 = 100000u * kQ16One;
constexpr std::size_t kMaximumCueCount = 128u;

bool validKind(AudioCueKind kind) {
    switch (kind) {
    case AudioCueKind::Impact:
    case AudioCueKind::Transition:
    case AudioCueKind::Riser:
    case AudioCueKind::Texture:
    case AudioCueKind::Accent:
    case AudioCueKind::Ambience:
        return true;
    }
    return false;
}

bool framesAtBeat(
    std::uint64_t beatQ16,
    const AudioCueGrid& grid,
    std::uint64_t& frames
) {
    if (beatQ16 > kMaximumBeatQ16) return false;

    const std::uint64_t wholeBeats = beatQ16 / kQ16One;
    const std::uint64_t fractionalBeat = beatQ16 % kQ16One;
    const std::uint64_t wholeNumerator =
        wholeBeats * grid.sample_rate * kFramesPerMinuteNumerator;
    const std::uint64_t fractionalNumerator =
        fractionalBeat * grid.sample_rate * kFramesPerMinuteNumerator;
    const std::uint64_t fractionalDenominator =
        static_cast<std::uint64_t>(grid.bpm_milli) * kQ16One;

    const std::uint64_t wholeFrames =
        (wholeNumerator + grid.bpm_milli / 2u) / grid.bpm_milli;
    const std::uint64_t fractionalFrames =
        (fractionalNumerator + fractionalDenominator / 2u) / fractionalDenominator;
    if (wholeFrames > std::numeric_limits<std::uint64_t>::max() - fractionalFrames) {
        return false;
    }
    frames = wholeFrames + fractionalFrames;
    return true;
}

} // namespace

bool scheduleAudioCues(
    const std::vector<AudioCueRequest>& requests,
    const AudioCueGrid& grid,
    std::vector<ScheduledAudioCue>& output,
    std::string& error
) {
    output.clear();
    error.clear();

    if (grid.bpm_milli < kMinimumBpmMilli ||
        grid.bpm_milli > kMaximumBpmMilli ||
        grid.sample_rate < kMinimumSampleRate ||
        grid.sample_rate > kMaximumSampleRate) {
        error = "audio cue grid is outside the supported tempo or sample-rate range";
        return false;
    }
    if (requests.empty() || requests.size() > kMaximumCueCount) {
        error = "audio cue count must be between one and the bounded planner capacity";
        return false;
    }

    std::unordered_set<std::uint32_t> cueIds;
    cueIds.reserve(requests.size());
    std::uint64_t previousBeat = 0u;
    bool first = true;

    for (const auto& request : requests) {
        if (request.cue_id == 0u || !validKind(request.kind) ||
            request.duration_milliseconds == 0u ||
            request.duration_milliseconds > kMaximumDurationMs ||
            request.gain_milli == 0u || request.gain_milli > 2000u ||
            request.priority > 100u ||
            request.beat_position_q16 > kMaximumBeatQ16) {
            error = "audio cue request has invalid identity, kind, duration, gain, priority, or beat position";
            output.clear();
            return false;
        }
        if (!cueIds.insert(request.cue_id).second) {
            error = "audio cue identifiers must be unique";
            output.clear();
            return false;
        }
        if (!first && request.beat_position_q16 < previousBeat) {
            error = "audio cue requests must be ordered by musical beat position";
            output.clear();
            return false;
        }
        first = false;
        previousBeat = request.beat_position_q16;

        std::uint64_t startFrame = 0u;
        if (!framesAtBeat(request.beat_position_q16, grid, startFrame)) {
            error = "audio cue start frame overflow";
            output.clear();
            return false;
        }
        const std::uint64_t durationFrames =
            (static_cast<std::uint64_t>(request.duration_milliseconds) *
                 grid.sample_rate +
             500u) /
            1000u;
        if (durationFrames == 0u ||
            startFrame > std::numeric_limits<std::uint64_t>::max() - durationFrames) {
            error = "audio cue duration is below one frame or overflows the frame clock";
            output.clear();
            return false;
        }
        output.push_back({
            request.cue_id,
            request.kind,
            startFrame,
            startFrame + durationFrames,
            request.gain_milli,
            request.priority
        });
    }
    return true;
}

} // namespace ventu::cinema
