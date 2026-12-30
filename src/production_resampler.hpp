#pragma once

#include <cstddef>
#include <vector>

namespace ventu {

struct AudioBuffer;

// Offline source-slice interpolator. prepare() allocates a phase table;
// sample() is deterministic and performs no allocations.
class ProductionResampler {
public:
    bool prepare(double sourceStepRatio) noexcept;

    double sample(const AudioBuffer& source,
                  std::size_t sourceStartFrame,
                  std::size_t sourceFrameCount,
                  double sourcePosition,
                  std::size_t channel) const noexcept;

    bool isPrepared() const noexcept { return _prepared; }

private:
    static constexpr std::size_t kPhaseCount = 1024u;

    std::vector<double> _phaseCoefficients;
    std::size_t _tapCount{0u};
    std::size_t _halfTaps{0u};
    double _sourceStepRatio{1.0};
    bool _unityStep{false};
    bool _prepared{false};
};

} // namespace ventu
