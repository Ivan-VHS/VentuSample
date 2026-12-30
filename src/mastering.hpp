#pragma once

#include "generator.hpp"

#include <cstddef>
#include <optional>
#include <string>

namespace ventu {

struct MasteringOptions {
    bool enabled{false};
    bool removeDc{true};
    int highPassHz{25};
    double inputGainDb{0.0};
    double ceilingDbtp{-1.0};
    double lookaheadMs{5.0};
    double releaseMs{80.0};
    unsigned oversampling{4u};
    bool normalizeIntegratedLufs{false};
    double targetIntegratedLufs{-11.0};
    double maxIntegratedGainDb{9.0};
    double maxIntegratedCutDb{12.0};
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
    double maxGainReductionDb{0.0};
    std::optional<double> inputIntegratedLufs;
    std::optional<double> outputIntegratedLufs;
    double loudnessNormalizationGainDb{0.0};
    bool loudnessNormalizationSkipped{false};
};

// Eight-times (default) windowed-sinc true-peak estimate in linear amplitude.
// Returns NaN for invalid audio or unsupported oversampling.
double estimateTruePeak(const AudioBuffer& audio, unsigned oversampling = 8u);

// Offline, linked-channel mastering. The input buffer is changed only when
// validation and processing both succeed. True peak uses windowed-sinc
// interpolation at the requested oversampling factor.
MasteringReport masterAudio(AudioBuffer& audio, const MasteringOptions& options);

} // namespace ventu
