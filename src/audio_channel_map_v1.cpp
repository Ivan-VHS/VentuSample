#include "audio_channel_map_v1.hpp"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <limits>
#include <sstream>

namespace ventu::evidence {
namespace {

ChannelMap invalidMap(
    std::uint32_t sampleRate,
    std::uint16_t channels,
    std::uint64_t frames,
    const char* message
) {
    ChannelMap result;
    result.sampleRate = sampleRate;
    result.channels = channels;
    result.totalFrames = frames;
    result.error = message;
    return result;
}

bool finiteRange(double value, double minimum, double maximum) {
    return std::isfinite(value) && value >= minimum && value <= maximum;
}

bool validSha256(const std::string& value) {
    if (value.size() != 64u) return false;
    for (const char ch : value) {
        if (!((ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f') ||
              (ch >= 'A' && ch <= 'F'))) return false;
    }
    return true;
}

} // namespace

const char* channelTopologyNameV1(ChannelTopology value) noexcept {
    switch (value) {
        case ChannelTopology::Silent: return "silent";
        case ChannelTopology::MonoSource: return "mono-source";
        case ChannelTopology::MonoDominant: return "mono-dominant";
        case ChannelTopology::Stereo: return "stereo";
        case ChannelTopology::Ambiguous: return "ambiguous";
        default: return nullptr;
    }
}

ChannelMap analyzeChannelMapV1(
    const float* interleavedSamples,
    std::uint32_t sampleRate,
    std::uint16_t channels,
    std::uint64_t frames,
    std::uint32_t windowFrames,
    double silenceFloor,
    double monoSideThresholdPercent,
    double minimumMonoCorrelation
) {
    if (interleavedSamples == nullptr) {
        return invalidMap(sampleRate, channels, frames, "audio samples must not be null");
    }
    if (sampleRate < 8000u || sampleRate > 192000u) {
        return invalidMap(sampleRate, channels, frames, "sample rate must be within 8000..192000 Hz");
    }
    if (channels == 0u || channels > 2u) {
        return invalidMap(sampleRate, channels, frames, "channel map supports mono or stereo input only");
    }
    if (frames == 0u || frames > 20000000ull ||
        frames > static_cast<std::uint64_t>(std::numeric_limits<std::size_t>::max() / channels)) {
        return invalidMap(sampleRate, channels, frames, "frame count is empty, too large, or overflows the sample index");
    }
    if (!finiteRange(silenceFloor, 0.0, 0.1) ||
        !finiteRange(monoSideThresholdPercent, 0.0, 10.0) ||
        !finiteRange(minimumMonoCorrelation, -1.0, 1.0)) {
        return invalidMap(sampleRate, channels, frames, "analysis thresholds are outside their safe ranges");
    }

    const std::uint32_t minimumWindowFrames = std::max<std::uint32_t>(1u, sampleRate / 1000u);
    if (windowFrames == 0u) windowFrames = std::max<std::uint32_t>(1u, sampleRate / 10u);
    if (windowFrames < minimumWindowFrames) {
        return invalidMap(sampleRate, channels, frames, "analysis windows must be at least 1 ms");
    }

    const std::uint64_t windowCount = ((frames - 1u) / windowFrames) + 1u;
    if (windowCount > 200000u) {
        return invalidMap(sampleRate, channels, frames, "analysis map exceeds the 200000-window bound");
    }

    ChannelMap result;
    result.sampleRate = sampleRate;
    result.channels = channels;
    result.totalFrames = frames;
    result.windowFrames = windowFrames;
    result.windows.reserve(static_cast<std::size_t>(windowCount));
    if (windowCount > 1u) result.transitions.reserve(static_cast<std::size_t>(windowCount - 1u));

    for (std::uint64_t startFrame = 0u; startFrame < frames;) {
        const std::uint64_t currentFrames = std::min<std::uint64_t>(frames - startFrame, windowFrames);
        double sumLeft = 0.0;
        double sumRight = 0.0;
        double squareLeft = 0.0;
        double squareRight = 0.0;
        double crossLeftRight = 0.0;
        double squareMid = 0.0;
        double squareSide = 0.0;
        double peak = 0.0;

        for (std::uint64_t offset = 0u; offset < currentFrames; ++offset) {
            const std::uint64_t frame = startFrame + offset;
            const std::size_t index = static_cast<std::size_t>(frame) * channels;
            const double left = static_cast<double>(interleavedSamples[index]);
            const double right = channels == 2u
                ? static_cast<double>(interleavedSamples[index + 1u]) : left;
            if (!std::isfinite(left) || !std::isfinite(right)) {
                return invalidMap(sampleRate, channels, frames, "audio contains a non-finite sample");
            }

            sumLeft += left;
            squareLeft += left * left;
            peak = std::max(peak, std::abs(left));
            if (channels == 2u) {
                sumRight += right;
                squareRight += right * right;
                crossLeftRight += left * right;
                peak = std::max(peak, std::abs(right));
            }
            const double mid = channels == 2u ? (left + right) * 0.5 : left;
            const double side = channels == 2u ? (left - right) * 0.5 : 0.0;
            squareMid += mid * mid;
            squareSide += side * side;
        }

        const double count = static_cast<double>(currentFrames);
        const double leftRms = std::sqrt(squareLeft / count);
        const double rightRms = channels == 2u ? std::sqrt(squareRight / count) : leftRms;
        const double midRms = std::sqrt(squareMid / count);
        const double sideRms = std::sqrt(squareSide / count);
        const double levelRms = std::sqrt(
            (squareLeft + (channels == 2u ? squareRight : 0.0)) /
            (count * static_cast<double>(channels)));
        const double totalMidSideEnergy = squareMid + squareSide;
        const double sideEnergyPercent = totalMidSideEnergy > 0.0
            ? 100.0 * squareSide / totalMidSideEnergy : 0.0;

        double correlation = 1.0;
        bool correlationValid = false;
        if (channels == 2u) {
            const double covariance = crossLeftRight - (sumLeft * sumRight / count);
            const double leftVariance = std::max(0.0, squareLeft - (sumLeft * sumLeft / count));
            const double rightVariance = std::max(0.0, squareRight - (sumRight * sumRight / count));
            const double denominator = std::sqrt(leftVariance * rightVariance);
            if (denominator > 1.0e-15 && std::isfinite(denominator)) {
                correlation = std::clamp(covariance / denominator, -1.0, 1.0);
                correlationValid = std::isfinite(correlation);
            } else if (sideRms <= 1.0e-12) {
                correlation = 1.0;
                correlationValid = true;
            }
        }

        ChannelWindow window;
        window.startFrame = startFrame;
        window.frameCount = currentFrames;
        window.leftRms = leftRms;
        window.rightRms = rightRms;
        window.midRms = midRms;
        window.sideRms = sideRms;
        window.sideEnergyPercent = std::clamp(sideEnergyPercent, 0.0, 100.0);
        window.stereoCorrelation = correlation;
        window.stereoCorrelationValid = correlationValid;
        window.levelRms = levelRms;

        if (peak <= silenceFloor) {
            window.topology = ChannelTopology::Silent;
        } else if (channels == 1u) {
            window.topology = ChannelTopology::MonoSource;
        } else if (window.sideEnergyPercent <= monoSideThresholdPercent &&
                   correlationValid && correlation >= minimumMonoCorrelation) {
            window.topology = ChannelTopology::MonoDominant;
        } else if (window.sideEnergyPercent <= monoSideThresholdPercent && !correlationValid) {
            window.topology = ChannelTopology::Ambiguous;
        } else {
            window.topology = ChannelTopology::Stereo;
        }

        if (!result.windows.empty() && result.windows.back().topology != window.topology) {
            result.transitions.push_back({startFrame, result.windows.back().topology, window.topology});
        }
        result.windows.push_back(window);
        startFrame += currentFrames;
    }

    result.valid = true;
    return result;
}

std::string canonicalChannelMapJsonV1(
    const ChannelMap& map,
    const std::string& sourceSha256,
    std::string& error
) {
    error.clear();
    if (!validSha256(sourceSha256)) {
        error = "source SHA-256 must contain exactly 64 hexadecimal characters.";
        return {};
    }
    if (!map.valid || map.sampleRate < 8000u || map.sampleRate > 192000u ||
        map.channels == 0u || map.channels > 2u || map.totalFrames == 0u ||
        map.totalFrames > 20000000ull || map.windowFrames == 0u ||
        map.windows.empty() || map.windows.size() > 200000u) {
        error = "channel map identity or bounds are invalid.";
        return {};
    }

    std::uint64_t cursor = 0u;
    for (const auto& window : map.windows) {
        if (window.startFrame != cursor || window.frameCount == 0u ||
            window.frameCount > map.totalFrames - cursor ||
            channelTopologyNameV1(window.topology) == nullptr ||
            !finiteRange(window.leftRms, 0.0, std::numeric_limits<double>::max()) ||
            !finiteRange(window.rightRms, 0.0, std::numeric_limits<double>::max()) ||
            !finiteRange(window.midRms, 0.0, std::numeric_limits<double>::max()) ||
            !finiteRange(window.sideRms, 0.0, std::numeric_limits<double>::max()) ||
            !finiteRange(window.sideEnergyPercent, 0.0, 100.0) ||
            !finiteRange(window.stereoCorrelation, -1.0, 1.0) ||
            !finiteRange(window.levelRms, 0.0, std::numeric_limits<double>::max())) {
            error = "channel map contains a malformed, non-finite, or non-contiguous window.";
            return {};
        }
        cursor += window.frameCount;
    }
    if (cursor != map.totalFrames) {
        error = "channel map windows do not cover the complete source.";
        return {};
    }

    std::ostringstream output;
    output << std::setprecision(17)
           << "{\"schema\":\"ventusample.source-channel-map.v1\","
           << "\"version\":1,\"source_sha256\":\"" << sourceSha256 << "\","
           << "\"sample_rate_hz\":" << map.sampleRate << ","
           << "\"channels\":" << map.channels << ","
           << "\"frame_count\":" << map.totalFrames << ","
           << "\"window_frames\":" << map.windowFrames << ","
           << "\"measurement_state\":\"measured\",\"read_only\":true,\"windows\":[";
    for (std::size_t index = 0u; index < map.windows.size(); ++index) {
        const auto& window = map.windows[index];
        if (index != 0u) output << ",";
        output << "{\"start_frame\":" << window.startFrame
               << ",\"frame_count\":" << window.frameCount
               << ",\"topology\":\"" << channelTopologyNameV1(window.topology) << "\""
               << ",\"left_rms\":" << window.leftRms
               << ",\"right_rms\":" << window.rightRms
               << ",\"mid_rms\":" << window.midRms
               << ",\"side_rms\":" << window.sideRms
               << ",\"side_energy_percent\":" << window.sideEnergyPercent
               << ",\"stereo_correlation\":" << window.stereoCorrelation
               << ",\"stereo_correlation_valid\":" << (window.stereoCorrelationValid ? "true" : "false")
               << ",\"level_rms\":" << window.levelRms << "}";
    }
    output << "],\"transitions\":[";
    for (std::size_t index = 0u; index < map.transitions.size(); ++index) {
        const auto& transition = map.transitions[index];
        if (transition.frame > map.totalFrames ||
            channelTopologyNameV1(transition.from) == nullptr ||
            channelTopologyNameV1(transition.to) == nullptr) {
            error = "channel map contains an invalid topology transition.";
            return {};
        }
        if (index != 0u) output << ",";
        output << "{\"frame\":" << transition.frame
               << ",\"from\":\"" << channelTopologyNameV1(transition.from)
               << "\",\"to\":\"" << channelTopologyNameV1(transition.to) << "\"}";
    }
    output << "],\"musical_grid_inferred\":false,\"universal_claim\":false}";
    return output.str();
}

} // namespace ventu::evidence
