#pragma once

#include <cstddef>

namespace ventu {

// Band-limited fractional-position sampler for offline source-chop rendering.
// sourceStep is the number of source frames advanced by one output frame.
// A step greater than one activates a correspondingly lower anti-alias cutoff.
double sampleWindowedSinc(const float* interleavedSamples,
                          std::size_t sourceFrames,
                          std::size_t channels,
                          std::size_t channel,
                          double sourcePosition,
                          double sourceStep) noexcept;

} // namespace ventu
