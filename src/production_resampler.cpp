#include "production_resampler.hpp"

#include "generator.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <vector>

namespace ventu {
namespace {

constexpr double kPi = 3.14159265358979323846;
constexpr double kMaximumSourceStepRatio = 24.0;
constexpr std::size_t kMinimumTapCount = 33u;
constexpr double kTapsPerInputFrame = 32.0;

double sinc(double value) noexcept {
    if (std::abs(value) < 1.0e-12) return 1.0;
    const double angle = kPi * value;
    return std::sin(angle) / angle;
}

} // namespace

bool ProductionResampler::prepare(double sourceStepRatio) noexcept {
    _prepared = false;
    _tapCount = 0u;
    _halfTaps = 0u;
    _sourceStepRatio = 1.0;
    _unityStep = false;
    _phaseCoefficients.clear();

    if (!std::isfinite(sourceStepRatio) || sourceStepRatio <= 0.0 ||
        sourceStepRatio > kMaximumSourceStepRatio) {
        return false;
    }

    const double requestedTaps = std::ceil(
        kTapsPerInputFrame * std::max(1.0, sourceStepRatio));
    if (!std::isfinite(requestedTaps) ||
        requestedTaps > static_cast<double>(std::numeric_limits<std::size_t>::max() - 1u)) {
        return false;
    }

    std::size_t tapCount = std::max(
        kMinimumTapCount, static_cast<std::size_t>(requestedTaps));
    if ((tapCount & 1u) == 0u) ++tapCount;
    if (tapCount > 769u ||
        (kPhaseCount + 1u) > std::numeric_limits<std::size_t>::max() / tapCount) {
        return false;
    }

    try {
        std::vector<double> coefficients((kPhaseCount + 1u) * tapCount, 0.0);
        const std::size_t halfTaps = tapCount / 2u;
        const double cutoff = sourceStepRatio > 1.0
            ? 0.94 / sourceStepRatio : 0.94;

        for (std::size_t phase = 0u; phase <= kPhaseCount; ++phase) {
            const double fraction = static_cast<double>(phase)
                / static_cast<double>(kPhaseCount);
            double coefficientSum = 0.0;
            const std::size_t base = phase * tapCount;

            for (std::size_t tap = 0u; tap < tapCount; ++tap) {
                const double normalizedWindowPosition =
                    static_cast<double>(tap) / static_cast<double>(tapCount - 1u);
                const double window = 0.42
                    - 0.5 * std::cos(2.0 * kPi * normalizedWindowPosition)
                    + 0.08 * std::cos(4.0 * kPi * normalizedWindowPosition);
                const double distance = static_cast<double>(
                    static_cast<std::ptrdiff_t>(tap)
                    - static_cast<std::ptrdiff_t>(halfTaps)) - fraction;
                const double coefficient = cutoff * sinc(cutoff * distance) * window;
                coefficients[base + tap] = coefficient;
                coefficientSum += coefficient;
            }

            if (!std::isfinite(coefficientSum) || std::abs(coefficientSum) < 1.0e-12)
                return false;

            for (std::size_t tap = 0u; tap < tapCount; ++tap)
                coefficients[base + tap] /= coefficientSum;
        }

        _phaseCoefficients.swap(coefficients);
        _tapCount = tapCount;
        _halfTaps = halfTaps;
        _sourceStepRatio = sourceStepRatio;
        _unityStep = std::abs(sourceStepRatio - 1.0) <= 1.0e-12;
    } catch (...) {
        _phaseCoefficients.clear();
        _tapCount = 0u;
        _halfTaps = 0u;
        return false;
    }

    _prepared = true;
    return true;
}

double ProductionResampler::sample(const AudioBuffer& source,
                                   std::size_t sourceStartFrame,
                                   std::size_t sourceFrameCount,
                                   double sourcePosition,
                                   std::size_t channel) const noexcept {
    if (!_prepared || source.channels < 1 || source.channels > 2 ||
        source.samples.empty() || !std::isfinite(sourcePosition) ||
        sourcePosition < 0.0 || sourceFrameCount == 0u ||
        !std::isfinite(_sourceStepRatio)) {
        return 0.0;
    }

    const std::size_t channels = static_cast<std::size_t>(source.channels);
    if (source.samples.size() % channels != 0u || channel >= channels) return 0.0;

    const std::size_t totalFrames = source.samples.size() / channels;
    if (sourceStartFrame >= totalFrames ||
        sourceFrameCount > totalFrames - sourceStartFrame ||
        sourcePosition >= static_cast<double>(sourceFrameCount) ||
        sourceFrameCount > static_cast<std::size_t>(
            std::numeric_limits<std::ptrdiff_t>::max())) {
        return 0.0;
    }

    const double centerValue = std::floor(sourcePosition);
    if (centerValue < 0.0 ||
        centerValue > static_cast<double>(std::numeric_limits<std::ptrdiff_t>::max())) {
        return 0.0;
    }

    const auto center = static_cast<std::ptrdiff_t>(centerValue);
    const double fraction = sourcePosition - centerValue;
    if (_unityStep && fraction <= 1.0e-12) {
        const std::size_t frame = sourceStartFrame + static_cast<std::size_t>(center);
        const float exact = source.samples[frame * channels + channel];
        return std::isfinite(static_cast<double>(exact))
            ? static_cast<double>(exact) : 0.0;
    }

    const double phaseValue = fraction * static_cast<double>(kPhaseCount);
    const auto phase = std::min(
        static_cast<std::size_t>(std::floor(phaseValue + 0.5)), kPhaseCount);
    const std::size_t coefficientBase = phase * _tapCount;
    const auto maximumFrame = static_cast<std::ptrdiff_t>(sourceFrameCount - 1u);
    double output = 0.0;

    for (std::size_t tap = 0u; tap < _tapCount; ++tap) {
        const auto relativeFrame = center
            + static_cast<std::ptrdiff_t>(tap)
            - static_cast<std::ptrdiff_t>(_halfTaps);
        const auto boundedFrame = std::clamp(
            relativeFrame, std::ptrdiff_t{0}, maximumFrame);
        const std::size_t sourceFrame = sourceStartFrame
            + static_cast<std::size_t>(boundedFrame);
        const double input = static_cast<double>(
            source.samples[sourceFrame * channels + channel]);
        if (!std::isfinite(input)) return 0.0;
        output += input * _phaseCoefficients[coefficientBase + tap];
    }

    return std::isfinite(output) ? output : 0.0;
}

} // namespace ventu
