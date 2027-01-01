#pragma once

#include "generator.hpp"

#include <cstddef>
#include <optional>
#include <string>

namespace ventu {

struct MasteringOptions {
    bool enabled{false};
    bool removeDc{true};
    int highPassHz{0};
    double inputGainDb{0.0};
    bool normalizeIntegratedLoudness{false};
    double targetIntegratedLufs{-18.0};
    double maxLoudnessGainDb{9.0};
    double maxIntegratedGainDb{9.0};
    double maxIntegratedCutDb{6.0};
    double ceilingDbtp{-1.0};
    double lookaheadMs{5.0};
    double releaseMs{80.0};
    unsigned oversampling{4u};
    // Optional first-order ADAA soft saturation. A zero mix preserves the
    // original transparent mastering path.
    double saturationDrive{1.5};
    double saturationMix{0.0};
    bool normalizeIntegratedLoudness{false};
    double targetIntegratedLufs{-14.0};
    double maxLoudnessGainDb{12.0};
    double maxIntegratedGainDb{12.0};
    double maxIntegratedCutDb{24.0};
};

struct MasteringReport {
    bool valid{false};
    bool processed{false};
    std::string message;
    std::size_t frames{0};
    double inputSamplePeak{0.0};
    double outputSamplePeak{0.0};
    double inputTruePeakDbtp{-240.0};
    double outputTruePeakDbtp{-240.0};
    double inputRms{0.0};
    double outputRms{0.0};
    double inputDcOffset{0.0};
    double outputDcOffset{0.0};
    std::optional<double> inputIntegratedLufs;
    std::optional<double> outputIntegratedLufs;
    double appliedLoudnessGainDb{0.0};
    bool loudnessNormalizationSkipped{false};
    double maxGainReductionDb{0.0};
    std::optional<double> inputIntegratedLufs;
    std::optional<double> outputIntegratedLufs;
    bool loudnessNormalizationSkipped{false};
    double appliedLoudnessGainDb{0.0};
    bool saturationApplied{false};
    double saturationDrive{0.0};
    double saturationMix{0.0};
    std::optional<double> inputIntegratedLufs;
    std::optional<double> outputIntegratedLufs;
    bool loudnessNormalizationSkipped{false};
    double appliedLoudnessGainDb{0.0};
};

// Eight-times (default) windowed-sinc true-peak estimate in linear amplitude.
// Returns NaN for invalid audio or unsupported oversampling.
double estimateTruePeak(const AudioBuffer& audio, unsigned oversampling = 8u);

// Offline, linked-channel mastering. The input buffer is changed only when
// validation and processing both succeed. True peak uses windowed-sinc
// interpolation at the requested oversampling factor.
MasteringReport masterAudio(AudioBuffer& audio, const MasteringOptions& options);

} // namespace ventu
