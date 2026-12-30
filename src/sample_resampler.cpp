#include "sample_resampler.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>

namespace ventu {
namespace {

constexpr std::ptrdiff_t kKernelRadius = 16;
constexpr double kPi = 3.14159265358979323846264338327950288;

double sinc(double value) noexcept
{
    if (std::abs(value) < 1.0e-12) return 1.0;
    const double angle = kPi * value;
    return std::sin(angle) / angle;
}

} // namespace

double sampleWindowedSinc(const float* samples,
                          std::size_t sourceFrames,
                          std::size_t channels,
                          std::size_t channel,
                          double sourcePosition,
                          double sourceStep) noexcept
{
    if (samples == nullptr || sourceFrames == 0u || channels == 0u ||
        channels > 32u || channel >= channels ||
        !std::isfinite(sourcePosition) || !std::isfinite(sourceStep) ||
        sourceStep <= 0.0 || sourceStep > 256.0 ||
        sourcePosition < 0.0 ||
        sourcePosition >= static_cast<double>(sourceFrames)) {
        return 0.0;
    }

    const double cutoff = std::min(1.0, 1.0 / sourceStep);
    const auto center = static_cast<std::ptrdiff_t>(std::floor(sourcePosition));
    const auto first = center - (kKernelRadius - 1);
    const auto last = center + kKernelRadius;
    double weightedSum = 0.0;
    double coefficientSum = 0.0;

    for (std::ptrdiff_t frame = first; frame <= last; ++frame) {
        const double distance = sourcePosition - static_cast<double>(frame);
        const double windowPosition = distance / static_cast<double>(kKernelRadius);
        if (std::abs(windowPosition) >= 1.0) continue;

        const double window = 0.42 + 0.5 * std::cos(kPi * windowPosition)
            + 0.08 * std::cos(2.0 * kPi * windowPosition);
        const double coefficient = cutoff * sinc(cutoff * distance) * window;
        const auto boundedFrame = std::clamp<std::ptrdiff_t>(
            frame, 0, static_cast<std::ptrdiff_t>(sourceFrames - 1u));
        const auto index = static_cast<std::size_t>(boundedFrame) * channels + channel;
        const double sample = static_cast<double>(samples[index]);
        if (!std::isfinite(sample)) return 0.0;

        weightedSum += sample * coefficient;
        coefficientSum += coefficient;
    }

    if (!std::isfinite(weightedSum) || !std::isfinite(coefficientSum) ||
        std::abs(coefficientSum) < std::numeric_limits<double>::epsilon()) {
        return 0.0;
    }
    return weightedSum / coefficientSum;
}

} // namespace ventu
