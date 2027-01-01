#include "ventusample/game_audio.h"

#include <array>
#include <cassert>

int main() {
    VentuGameAudioEngine engine{};
    const VentuGameAudioConfig config{48000u, 256u, 4u, 2u};
    assert(ventu_game_audio_init(&engine, config) == VENTU_GAME_AUDIO_OK);

    std::array<float, 512u> output{};
    assert(ventu_game_audio_render_f32(
        &engine, output.data(), output.size(), 256u
    ) == VENTU_GAME_AUDIO_OK);

    VentuGameAudioStats stats{};
    assert(ventu_game_audio_stats_snapshot(&engine, &stats) == VENTU_GAME_AUDIO_OK);
    assert(stats.rendered_frames == 256u);

    return 0;
}
