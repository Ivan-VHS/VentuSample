#include "daw_render.hpp"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>
#include <utility>

namespace {
void require(bool value, const char* message) {
    if (!value) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}
void testOfflineMasteredBounce() {
    using namespace ventu::daw;
    Project project;
    project.name = "Offline DAW bounce";
    Track track;
    track.id = 1u;
    track.name = "Print source";
    auto source = std::make_shared<AudioAsset>();
    source->id = "loud-sine";
    source->sampleRate = 48000u;
    source->channels = 2u;
    constexpr std::size_t frames = 4800u;
    source->samples.resize(frames * 2u);
    for (std::size_t frame = 0u; frame < frames; ++frame) {
        const float sample = 1.5f * std::sin(static_cast<float>(2.0 * 3.14159265358979323846 * 440.0 *
                                                               static_cast<double>(frame) / 48000.0));
        source->samples[frame * 2u] = sample;
        source->samples[frame * 2u + 1u] = sample;
    }
    Clip clip;
    clip.id = "print-clip";
    clip.lengthFrames = frames;
    clip.takes.push_back({"print-take", "Loud take", source, 0u, frames});
    track.clips.push_back(std::move(clip));
    project.tracks.push_back(std::move(track));

    OfflineRenderOptions options;
    options.blockFrames = 256u;
    options.mastering.enabled = true;
    options.mastering.removeDc = false;
    options.mastering.highPassHz = 0;
    options.mastering.ceilingDbtp = -1.0;
    options.mastering.lookaheadMs = 3.0;
    options.mastering.releaseMs = 80.0;
    options.mastering.oversampling = 4u;

    const auto result = renderOffline(project, options);
    require(result.valid, "offline DAW bounce and mastering should succeed");
    require(result.audio.sampleRate == 48000 && result.audio.channels == 2,
            "bounce should retain project audio format");
    require(result.audio.samples.size() == frames * 2u, "bounce should cover the complete clip");
    require(result.mastering.processed, "mastering pass should be recorded in the render result");
    require(result.mastering.maxGainReductionDb > 0.1,
            "true-peak limiter should reduce the deliberately hot source");
    require(result.mastering.outputTruePeakDbtp <= -0.9,
            "mastered bounce should respect its true-peak ceiling");
}
void testEmptyProjectRejected() {
    const auto result = ventu::daw::renderOffline(ventu::daw::Project{});
    require(!result.valid && !result.error.empty(), "empty project should not render a silent deliverable");
}
}
int main() {
    testOfflineMasteredBounce();
    testEmptyProjectRejected();
    std::cout << "Ventu DAW offline render tests passed\n";
    return EXIT_SUCCESS;
}
