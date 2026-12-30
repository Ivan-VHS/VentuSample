#include "cue_timeline.hpp"

#include <cassert>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

using namespace ventu::cinema;

static void test_beat_positions_map_to_stable_sample_frames() {
    const std::vector<AudioCueRequest> requests = {
        {1u, 0u, AudioCueKind::Impact, 250u, 800u, 90u},
        {2u, 65536u, AudioCueKind::Transition, 500u, 600u, 40u},
        {3u, 131072u, AudioCueKind::Riser, 1000u, 500u, 30u}
    };
    const AudioCueGrid grid{120000u, 48000u};
    std::vector<ScheduledAudioCue> first;
    std::vector<ScheduledAudioCue> second;
    std::string error;

    assert(scheduleAudioCues(requests, grid, first, error));
    assert(scheduleAudioCues(requests, grid, second, error));
    assert(first == second);
    assert(first.size() == 3u);
    assert(first[0].start_frame == 0u);
    assert(first[1].start_frame == 24000u);
    assert(first[2].start_frame == 48000u);
    assert(first[0].end_frame - first[0].start_frame == 12000u);
    assert(first[2].kind == AudioCueKind::Riser);
}

static void test_invalid_requests_and_budget_are_rejected() {
    std::vector<ScheduledAudioCue> output;
    std::string error;
    const std::vector<AudioCueRequest> invalid_gain = {
        {1u, 0u, AudioCueKind::Impact, 250u, 2501u, 90u}
    };
    assert(!scheduleAudioCues(invalid_gain, AudioCueGrid{120000u, 48000u}, output, error));
    assert(output.empty());
    assert(!error.empty());

    const std::vector<AudioCueRequest> invalid_time = {
        {1u, 0u, AudioCueKind::Impact, 0u, 500u, 10u}
    };
    assert(!scheduleAudioCues(invalid_time, AudioCueGrid{120000u, 48000u}, output, error));

    const std::vector<AudioCueRequest> unsorted = {
        {1u, 65536u, AudioCueKind::Impact, 250u, 500u, 10u},
        {2u, 0u, AudioCueKind::Riser, 500u, 500u, 10u}
    };
    assert(!scheduleAudioCues(unsorted, AudioCueGrid{120000u, 48000u}, output, error));

    assert(!scheduleAudioCues({}, AudioCueGrid{0u, 48000u}, output, error));
}

static void test_sample_rate_and_frame_overflow_are_bounded() {
    std::vector<ScheduledAudioCue> output;
    std::string error;
    const std::vector<AudioCueRequest> requests = {
        {1u, 0u, AudioCueKind::Impact, 100u, 1000u, 100u}
    };
    assert(!scheduleAudioCues(requests, AudioCueGrid{120000u, 7000u}, output, error));
    assert(!scheduleAudioCues(requests, AudioCueGrid{120000u, 384000u}, output, error));
    assert(!scheduleAudioCues(requests, AudioCueGrid{30001u, 48000u}, output, error));
}

int main() {
    test_beat_positions_map_to_stable_sample_frames();
    test_invalid_requests_and_budget_are_rejected();
    test_sample_rate_and_frame_overflow_are_bounded();
    std::cout << "VentuSample cue timeline tests passed\n";
    return 0;
}
