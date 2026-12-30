#include "audio_channel_map_v1.hpp"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

namespace {
void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << '\\n';
        std::exit(EXIT_FAILURE);
    }
}
}

int main() {
    constexpr std::uint32_t sampleRate = 48000u;
    constexpr std::uint64_t frames = 96000u;
    constexpr std::uint32_t windowFrames = 4800u;
    constexpr double pi = 3.14159265358979323846;

    std::vector<float> stereoThenMono(static_cast<std::size_t>(frames) * 2u);
    for (std::uint64_t frame = 0u; frame < frames; ++frame) {
        const double time = static_cast<double>(frame) / static_cast<double>(sampleRate);
        const double left = 0.25 * std::sin(2.0 * pi * 220.0 * time);
        const double right = frame < sampleRate
            ? 0.25 * std::sin(2.0 * pi * 331.0 * time) : left;
        stereoThenMono[static_cast<std::size_t>(frame) * 2u] = static_cast<float>(left);
        stereoThenMono[static_cast<std::size_t>(frame) * 2u + 1u] = static_cast<float>(right);
    }
    const auto original = stereoThenMono;
    const auto measured = ventu::evidence::analyzeChannelMapV1(
        stereoThenMono.data(), sampleRate, 2u, frames, windowFrames);
    require(measured.valid, "valid interleaved source must produce a channel map");
    require(measured.windows.size() == 20u, "100 ms windows must cover a two-second fixture");
    require(measured.windows[0].topology == ventu::evidence::ChannelTopology::Stereo,
            "independent opening channels must remain stereo");
    require(measured.windows[9].topology == ventu::evidence::ChannelTopology::Stereo,
            "final pre-transition window must remain stereo");
    require(measured.windows[10].topology == ventu::evidence::ChannelTopology::MonoDominant,
            "identical channels after one second must be detected as mono-dominant");
    require(!measured.transitions.empty() && measured.transitions[0].frame == sampleRate,
            "first topology transition must retain the measured frame boundary");
    require(stereoThenMono == original, "analysis must not mutate source audio");

    std::string error;
    const auto json = ventu::evidence::canonicalChannelMapJsonV1(
        measured, std::string(64, 'b'), error);
    require(!json.empty() && error.empty(), "valid measured map must serialize");
    require(json.find("ventusample.source-channel-map.v1") != std::string::npos,
            "sidecar must carry a versioned schema");
    require(json.find("\\\"frame\\\":48000") != std::string::npos,
            "sidecar must preserve the measured stereo-to-mono transition frame");
    require(json.find("\\\"start_frame\\\":48000") != std::string::npos,
            "sidecar must preserve the first mono-dominant window start");
    require(json.find("\\\"musical_grid_inferred\\\":false") != std::string::npos,
            "sidecar must declare that no musical grid was inferred");
    require(json == ventu::evidence::canonicalChannelMapJsonV1(
                measured, std::string(64, 'b'), error),
            "sidecar serialization must be deterministic");
    require(ventu::evidence::canonicalChannelMapJsonV1(measured, "bad", error).empty(),
            "invalid source digest must be rejected");

    std::vector<float> mono(4800u, 0.2f);
    const auto monoMap = ventu::evidence::analyzeChannelMapV1(
        mono.data(), sampleRate, 1u, mono.size());
    require(monoMap.valid && monoMap.windows[0].topology == ventu::evidence::ChannelTopology::MonoSource,
            "one-channel WAV must be reported as mono-source");

    std::vector<float> inverted(9600u * 2u);
    for (std::size_t frame = 0u; frame < 9600u; ++frame) {
        const float sample = static_cast<float>(0.2 * std::sin(
            2.0 * pi * 440.0 * static_cast<double>(frame) / static_cast<double>(sampleRate)));
        inverted[frame * 2u] = sample;
        inverted[frame * 2u + 1u] = -sample;
    }
    const auto invertedMap = ventu::evidence::analyzeChannelMapV1(
        inverted.data(), sampleRate, 2u, 9600u, 4800u);
    require(invertedMap.valid && invertedMap.windows[0].topology == ventu::evidence::ChannelTopology::Stereo,
            "phase-inverted stereo must not be mislabeled as mono");
    require(invertedMap.windows[0].stereoCorrelationValid &&
            invertedMap.windows[0].stereoCorrelation < -0.99,
            "phase inversion must be visible in the correlation evidence");

    std::vector<float> silence(9600u * 2u, 0.0f);
    const auto silenceMap = ventu::evidence::analyzeChannelMapV1(
        silence.data(), sampleRate, 2u, 9600u, 4800u);
    require(silenceMap.valid && silenceMap.windows[0].topology == ventu::evidence::ChannelTopology::Silent,
            "silence must not be classified as mono-dominant audio");

    mono[20] = std::numeric_limits<float>::quiet_NaN();
    require(!ventu::evidence::analyzeChannelMapV1(
                mono.data(), sampleRate, 1u, mono.size()).valid,
            "non-finite samples must fail closed");
    require(!ventu::evidence::analyzeChannelMapV1(
                silence.data(), sampleRate, 3u, silence.size() / 3u).valid,
            "unsupported multichannel topology must fail closed");
    require(!ventu::evidence::analyzeChannelMapV1(
                silence.data(), sampleRate, 2u, 9600u, 1u).valid,
            "sub-millisecond windows must be rejected");

    std::cout << "VentuSample source channel map v1 tests passed.\\n";
    return 0;
}
