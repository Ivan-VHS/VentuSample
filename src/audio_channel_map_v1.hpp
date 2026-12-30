#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace ventu::evidence {

enum class ChannelTopology : std::uint8_t {
    Silent = 1,
    MonoSource = 2,
    MonoDominant = 3,
    Stereo = 4,
    Ambiguous = 5
};

struct ChannelWindow {
    std::uint64_t startFrame{};
    std::uint64_t frameCount{};
    ChannelTopology topology{ChannelTopology::Ambiguous};
    double leftRms{};
    double rightRms{};
    double midRms{};
    double sideRms{};
    double sideEnergyPercent{};
    double stereoCorrelation{1.0};
    bool stereoCorrelationValid{false};
    double levelRms{};
};

struct ChannelTransition {
    std::uint64_t frame{};
    ChannelTopology from{ChannelTopology::Ambiguous};
    ChannelTopology to{ChannelTopology::Ambiguous};
};

struct ChannelMap {
    bool valid{false};
    std::string error;
    std::uint32_t sampleRate{};
    std::uint16_t channels{};
    std::uint64_t totalFrames{};
    std::uint32_t windowFrames{};
    std::vector<ChannelWindow> windows;
    std::vector<ChannelTransition> transitions;
};

/// Read-only windowed topology analysis of interleaved normalized float PCM.
/// A zero window size selects 100 ms; windows shorter than 1 ms are rejected.
ChannelMap analyzeChannelMapV1(
    const float* interleavedSamples,
    std::uint32_t sampleRate,
    std::uint16_t channels,
    std::uint64_t frames,
    std::uint32_t windowFrames = 0u,
    double silenceFloor = 1.0e-6,
    double monoSideThresholdPercent = 1.0,
    double minimumMonoCorrelation = 0.98
);

/// Deterministic source-bound sidecar JSON. The source digest must be SHA-256.
std::string canonicalChannelMapJsonV1(
    const ChannelMap& map,
    const std::string& sourceSha256,
    std::string& error
);

const char* channelTopologyNameV1(ChannelTopology value) noexcept;

} // namespace ventu::evidence
