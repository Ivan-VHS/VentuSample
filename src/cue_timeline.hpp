#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace ventu::cinema {

enum class AudioCueKind : std::uint8_t {
    Impact,
    Transition,
    Riser,
    Texture,
    Accent,
    Ambience
};

struct AudioCueGrid {
    std::uint32_t bpm_milli{120000};
    std::uint32_t sample_rate{48000};
};

struct AudioCueRequest {
    std::uint32_t cue_id{};
    std::uint64_t beat_position_q16{};
    AudioCueKind kind{AudioCueKind::Impact};
    std::uint32_t duration_milliseconds{};
    std::uint16_t gain_milli{1000};
    std::uint8_t priority{};
};

struct ScheduledAudioCue {
    std::uint32_t cue_id{};
    AudioCueKind kind{AudioCueKind::Impact};
    std::uint64_t start_frame{};
    std::uint64_t end_frame{};
    std::uint16_t gain_milli{1000};
    std::uint8_t priority{};

    friend bool operator==(const ScheduledAudioCue&, const ScheduledAudioCue&) = default;
};

/*
 * Maps procedural sound cues onto a musical grid using integer-only timing.
 * This module schedules existing synthesis assets; it does not synthesize PCM.
 * Q16 beat positions and sample frames keep placement deterministic.
 */
bool scheduleAudioCues(
    const std::vector<AudioCueRequest>& requests,
    const AudioCueGrid& grid,
    std::vector<ScheduledAudioCue>& output,
    std::string& error
);

} // namespace ventu::cinema
