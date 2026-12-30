#include "procedural_instrument.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <new>
#include <utility>

namespace ventu::procedural {
namespace {
constexpr double kPi = 3.1415926535897932384626433832795;
constexpr std::size_t kDelayCapacity = 16384u;
constexpr std::size_t kMaxFrames = 10u * 1000u * 1000u;
constexpr std::size_t kModeCount = 8u;

class XorShift32 final {
public:
    explicit XorShift32(std::uint32_t seed = 1u) noexcept
        : state_(seed == 0u ? 0xA341316Cu : seed) {}

    [[nodiscard]] std::uint32_t next() noexcept {
        std::uint32_t value = state_;
        value ^= value << 13u;
        value ^= value >> 17u;
        value ^= value << 5u;
        state_ = value;
        return value;
    }

    [[nodiscard]] float signedUnit() noexcept {
        return static_cast<float>(next() >> 8u) * (1.0F / 8388607.5F) - 1.0F;
    }

private:
    std::uint32_t state_;
};

[[nodiscard]] float clampGene(float value) noexcept {
    return std::clamp(value, 0.0F, 1.0F);
}

[[nodiscard]] float randomUnit(XorShift32& rng) noexcept {
    return 0.5F * (rng.signedUnit() + 1.0F);
}

[[nodiscard]] float midiFrequency(int note) noexcept {
    return 440.0F * std::pow(2.0F, (static_cast<float>(note) - 69.0F) / 12.0F);
}

[[nodiscard]] float polyBlep(float phase, float increment) noexcept {
    if (phase < increment) {
        const float t = phase / increment;
        return t + t - t * t - 1.0F;
    }
    if (phase > 1.0F - increment) {
        const float t = (phase - 1.0F) / increment;
        return t * t + t + t + 1.0F;
    }
    return 0.0F;
}

[[nodiscard]] double spectralCentroid(const AudioBuffer& audio,
                                     std::size_t startFrame) noexcept {
    constexpr std::size_t windowSize = 512u;
    if (audio.channels != 2 || audio.sampleRate == 0 ||
        startFrame > audio.frames() || audio.frames() - startFrame < windowSize) {
        return 0.0;
    }

    std::array<double, windowSize> mono{};
    for (std::size_t i = 0u; i < windowSize; ++i) {
        const std::size_t sample = (startFrame + i) * 2u;
        const double left = static_cast<double>(audio.samples[sample]);
        const double right = static_cast<double>(audio.samples[sample + 1u]);
        const double window = 0.5 - 0.5 * std::cos(
            2.0 * kPi * static_cast<double>(i) / static_cast<double>(windowSize - 1u));
        mono[i] = 0.5 * (left + right) * window;
    }

    double weightedMagnitude = 0.0;
    double magnitudeSum = 0.0;
    for (std::size_t bin = 1u; bin <= windowSize / 2u; ++bin) {
        double real = 0.0;
        double imaginary = 0.0;
        const double angularStep = 2.0 * kPi * static_cast<double>(bin)
            / static_cast<double>(windowSize);
        for (std::size_t frame = 0u; frame < windowSize; ++frame) {
            const double angle = angularStep * static_cast<double>(frame);
            real += mono[frame] * std::cos(angle);
            imaginary -= mono[frame] * std::sin(angle);
        }
        const double magnitude = std::hypot(real, imaginary);
        const double frequency = static_cast<double>(bin)
            * static_cast<double>(audio.sampleRate) / static_cast<double>(windowSize);
        weightedMagnitude += frequency * magnitude;
        magnitudeSum += magnitude;
    }
    return magnitudeSum > 1.0e-12 ? weightedMagnitude / magnitudeSum : 0.0;
}

[[nodiscard]] double clampScore(double value) noexcept {
    return std::clamp(value, 0.0, 100.0);
}

} // namespace

bool InstrumentGenome::valid() const noexcept {
    const auto inRange = [](float value) noexcept {
        return std::isfinite(value) && value >= 0.0F && value <= 1.0F;
    };
    const auto type = static_cast<std::uint8_t>(archetype);
    return type <= static_cast<std::uint8_t>(Archetype::VirtualAnalog)
        && inRange(brightness) && inRange(damping) && inRange(inharmonicity)
        && inRange(attackChaos) && inRange(bodyResonance) && inRange(analogDrift)
        && inRange(warmthDrive) && inRange(stereoSpread);
}

struct InstrumentEngine::Voice {
    std::array<float, kDelayCapacity> delay{};
    std::array<float, kModeCount> modePhase{};
    std::array<float, kModeCount> modeIncrement{};
    std::array<float, kModeCount> modeAmplitude{};
    std::array<float, kModeCount> modeDecay{};
    std::size_t delayLength{0u};
    std::size_t writeIndex{0u};
    std::size_t age{0u};
    std::size_t offFrame{0u};
    std::size_t attackFrames{0u};
    std::size_t attackPosition{0u};
    int note{-1};
    float envelope{0.0F};
    float lowpass{0.0F};
    float allpassInput{0.0F};
    float allpassOutput{0.0F};
    float bodyOne{0.0F};
    float bodyTwo{0.0F};
    float analogPhase{0.0F};
    float panLeft{0.70710678F};
    float panRight{0.70710678F};
    float releaseCoefficient{0.9999F};
    float attackCoefficient{0.01F};
    float baseFrequency{440.0F};
    float damping{0.99F};
    float brightness{0.5F};
    float dispersion{0.0F};
    float velocity{0.0F};
    float driftA{0.0F};
    float driftB{0.0F};
    float driftC{0.0F};
    bool active{false};
    bool releasing{false};
    Archetype archetype{Archetype::LivingString};
    XorShift32 rng{};

    void clear() noexcept {
        delay.fill(0.0F);
        modePhase.fill(0.0F);
        modeIncrement.fill(0.0F);
        modeAmplitude.fill(0.0F);
        modeDecay.fill(1.0F);
        delayLength = 0u;
        writeIndex = 0u;
        age = 0u;
        offFrame = 0u;
        attackFrames = 0u;
        attackPosition = 0u;
        note = -1;
        envelope = 0.0F;
        lowpass = allpassInput = allpassOutput = 0.0F;
        bodyOne = bodyTwo = analogPhase = 0.0F;
        driftA = driftB = driftC = 0.0F;
        active = releasing = false;
    }

    void trigger(const InstrumentGenome& genome, std::uint32_t sampleRate,
                 std::size_t voiceAge, std::size_t releaseFrame,
                 int midiNote, float velocityValue, float pan,
                 std::uint32_t seed) noexcept {
        age = voiceAge;
        offFrame = releaseFrame;
        note = midiNote;
        velocity = std::clamp(velocityValue, 0.0F, 1.0F);
        archetype = genome.archetype;
        brightness = 0.08F + genome.brightness * 0.90F;
        damping = 0.965F + genome.damping * 0.033F;
        dispersion = genome.inharmonicity * 0.72F;
        rng = XorShift32(seed);
        active = true;
        releasing = false;
        envelope = 0.0F;
        lowpass = allpassInput = allpassOutput = 0.0F;
        bodyOne = bodyTwo = analogPhase = 0.0F;
        attackPosition = 0u;
        attackFrames = static_cast<std::size_t>(sampleRate)
            * static_cast<std::size_t>(4u + static_cast<unsigned>(genome.attackChaos * 36.0F)) / 1000u;
        const float attackSeconds = 0.002F + genome.attackChaos * 0.034F;
        attackCoefficient = 1.0F - std::exp(-1.0F
            / (static_cast<float>(sampleRate) * attackSeconds));
        const float angle = (std::clamp(pan, -1.0F, 1.0F) + 1.0F)
            * static_cast<float>(kPi * 0.25);
        panLeft = std::cos(angle);
        panRight = std::sin(angle);
        releaseCoefficient = std::exp(-1.0F / (static_cast<float>(sampleRate)
            * (0.08F + genome.damping * 0.52F)));

        const float frequency = std::max(20.0F, midiFrequency(midiNote));
        baseFrequency = frequency;
        const float period = static_cast<float>(sampleRate) / frequency;
        delayLength = std::clamp(static_cast<std::size_t>(period), std::size_t{4u}, kDelayCapacity - 2u);
        writeIndex = 0u;
        const std::size_t pick = std::clamp(
            static_cast<std::size_t>(static_cast<float>(delayLength)
                * (0.08F + genome.attackChaos * 0.38F)),
            std::size_t{1u}, delayLength - 1u);
        for (std::size_t i = 0u; i < delayLength; ++i) {
            const float triangle = i < pick
                ? static_cast<float>(i) / static_cast<float>(pick)
                : 1.0F - static_cast<float>(i - pick)
                    / static_cast<float>(std::max<std::size_t>(1u, delayLength - pick));
            const float noise = rng.signedUnit() * (0.15F + 0.38F * genome.attackChaos);
            delay[i] = delay[i] * 0.12F
                + (0.68F * triangle + noise) * (0.20F + 0.80F * this->velocity);
        }

        constexpr std::array<float, kModeCount> rodRatios{
            1.0F, 2.756F, 5.404F, 8.933F, 13.34F, 18.64F, 24.84F, 31.94F
        };
        constexpr std::array<float, kModeCount> membraneRatios{
            1.0F, 1.593F, 2.135F, 2.295F, 2.653F, 2.917F, 3.155F, 3.501F
        };
        const auto& ratios = genome.bodyResonance > 0.58F ? rodRatios : membraneRatios;
        for (std::size_t mode = 0u; mode < kModeCount; ++mode) {
            const float order = static_cast<float>(mode + 1u);
            const float inharmonic = std::sqrt(1.0F
                + genome.inharmonicity * 0.0008F * order * order);
            const float modeFrequency = std::min(
                static_cast<float>(sampleRate) * 0.45F,
                frequency * ratios[mode] * inharmonic);
            modeIncrement[mode] = modeFrequency / static_cast<float>(sampleRate);
            modePhase[mode] = randomUnit(rng);
            modeAmplitude[mode] = std::pow(brightness, 0.65F * static_cast<float>(mode))
                / std::sqrt(order) * (mode == 0u ? 0.72F : 0.30F);
            const float decaySeconds = (0.16F + genome.damping * 3.4F)
                / (1.0F + static_cast<float>(mode) * 0.58F);
            modeDecay[mode] = std::exp(-1.0F
                / (static_cast<float>(sampleRate) * decaySeconds));
        }
    }

    [[nodiscard]] float process(const InstrumentGenome& genome,
                                std::size_t frame,
                                std::uint32_t sampleRate) noexcept {
        if (!active) return 0.0F;
        if (!releasing && frame >= offFrame) releasing = true;

        if (releasing) envelope *= releaseCoefficient;
        else envelope += (1.0F - envelope) * attackCoefficient;
        if (envelope < 1.0e-5F) {
            active = false;
            return 0.0F;
        }

        const float white = rng.signedUnit() * 0.000015F;
        driftA = 0.9995F * driftA + white * 0.20F;
        driftB = 0.9850F * driftB + white * 0.40F;
        driftC = 0.9500F * driftC + white * 0.40F;
        const float drift = std::clamp((driftA + driftB + driftC)
            * genome.analogDrift * 0.16F, -0.0035F, 0.0035F);

        float stringSample = 0.0F;
        if (archetype == Archetype::LivingString || archetype == Archetype::HybridWaveguide) {
            const float targetPeriod = std::clamp(
                static_cast<float>(sampleRate) / std::max(20.0F, baseFrequency * (1.0F + drift)),
                4.0F, static_cast<float>(delayLength - 2u));
            const std::size_t delayInteger = static_cast<std::size_t>(targetPeriod);
            const float fraction = targetPeriod - static_cast<float>(delayInteger);
            const std::size_t read0 = (writeIndex + delayLength - delayInteger) % delayLength;
            const std::size_t read1 = (read0 + delayLength - 1u) % delayLength;
            const float delayed = delay[read0] + (delay[read1] - delay[read0]) * fraction;
            lowpass += brightness * (delayed - lowpass);
            const float allpass = dispersion * lowpass + allpassInput - dispersion * allpassOutput;
            allpassInput = lowpass;
            allpassOutput = allpass;
            const float feedback = std::tanh((allpass + bodyOne * genome.bodyResonance * 0.08F)
                * (1.0F + genome.warmthDrive * 0.5F)) * damping;
            delay[writeIndex] = feedback;
            writeIndex = (writeIndex + 1u) % delayLength;
            bodyOne += 0.075F * (feedback - bodyOne);
            bodyTwo += 0.014F * (bodyOne - bodyTwo);
            stringSample = feedback * 0.74F + (bodyOne - bodyTwo) * genome.bodyResonance * 0.70F;
        }

        float modalSample = 0.0F;
        if (archetype == Archetype::ModalBody || archetype == Archetype::HybridWaveguide) {
            for (std::size_t mode = 0u; mode < kModeCount; ++mode) {
                modalSample += std::sin(modePhase[mode] * static_cast<float>(2.0 * kPi))
                    * modeAmplitude[mode];
                modePhase[mode] += modeIncrement[mode] * (1.0F + drift);
                if (modePhase[mode] >= 1.0F) modePhase[mode] -= 1.0F;
                modeAmplitude[mode] *= modeDecay[mode];
            }
            modalSample *= 0.42F;
        } else if (archetype == Archetype::VirtualAnalog) {
            const float frequency = std::max(20.0F, baseFrequency * (1.0F + drift));
            const float increment = std::clamp(frequency / static_cast<float>(sampleRate),
                                               0.00001F, 0.45F);
            const float saw = 2.0F * analogPhase - 1.0F - polyBlep(analogPhase, increment);
            analogPhase += increment;
            if (analogPhase >= 1.0F) analogPhase -= 1.0F;
            modalSample = saw * (0.48F + brightness * 0.18F);
        }

        float attackNoise = 0.0F;
        if (attackPosition < attackFrames) {
            const float remaining = 1.0F - static_cast<float>(attackPosition)
                / static_cast<float>(std::max<std::size_t>(1u, attackFrames));
            attackNoise = rng.signedUnit() * remaining * genome.attackChaos * 0.12F;
            ++attackPosition;
        }
        const float source = archetype == Archetype::HybridWaveguide
            ? 0.78F * stringSample + 0.22F * modalSample
            : (archetype == Archetype::LivingString ? stringSample : modalSample);
        return (source + attackNoise) * envelope * velocity * 0.34F;
    }
};

InstrumentEngine::InstrumentEngine() = default;
InstrumentEngine::~InstrumentEngine() = default;

bool InstrumentEngine::prepare(const RenderLimits& limits, std::string& error) {
    error.clear();
    if (limits.sampleRate < 22050u || limits.sampleRate > 192000u) {
        error = "sample rate must be between 22050 and 192000 Hz";
        return false;
    }
    if (limits.maxFrames == 0u || limits.maxFrames > kMaxFrames) {
        error = "maximum render length must be between 1 and 10000000 frames";
        return false;
    }
    if (limits.maxVoices == 0u || limits.maxVoices > 64u) {
        error = "voice count must be between 1 and 64";
        return false;
    }
    try {
        std::vector<Voice> preparedVoices(limits.maxVoices);
        limits_ = limits;
        voices_ = std::move(preparedVoices);
        ageCounter_ = 0u;
        prepared_ = true;
    } catch (const std::bad_alloc&) {
        error = "unable to allocate procedural voice state";
        return false;
    }
    return true;
}

void InstrumentEngine::reset() noexcept {
    for (auto& voice : voices_) voice.clear();
    ageCounter_ = 0u;
    dcInputLeft_ = dcInputRight_ = 0.0F;
    dcOutputLeft_ = dcOutputRight_ = 0.0F;
}

RenderResult InstrumentEngine::render(const InstrumentGenome& genome,
                                       std::span<const MidiNoteEvent> notes,
                                       std::size_t frameCount) {
    RenderResult result;
    if (!prepared_) {
        result.error = "instrument engine must be prepared before rendering";
        return result;
    }
    if (!genome.valid()) {
        result.error = "instrument genome contains an invalid archetype or out-of-range gene";
        return result;
    }
    if (frameCount == 0u || frameCount > limits_.maxFrames
        || frameCount > std::numeric_limits<std::size_t>::max() / 2u) {
        result.error = "requested frame count is outside the prepared render limit";
        return result;
    }

    std::size_t previousFrame = 0u;
    bool first = true;
    for (const auto& note : notes) {
        if (note.frame >= frameCount || note.durationFrames == 0u
            || note.note < 0 || note.note > 127
            || note.velocity < 1 || note.velocity > 127
            || note.channel > 15u) {
            result.error = "MIDI note event contains an invalid frame, duration, note, velocity or channel";
            return result;
        }
        if (!first && note.frame < previousFrame) {
            result.error = "MIDI note events must be ordered by ascending frame";
            return result;
        }
        previousFrame = note.frame;
        first = false;
    }

    try {
        result.audio.sampleRate = static_cast<int>(limits_.sampleRate);
        result.audio.channels = 2;
        result.audio.samples.assign(frameCount * 2u, 0.0F);
        result.audio.midiNotes.assign(notes.begin(), notes.end());
    } catch (const std::bad_alloc&) {
        result.error = "unable to allocate offline render buffer";
        result.audio = {};
        return result;
    }

    reset();
    std::size_t nextNote = 0u;
    const float width = genome.stereoSpread;
    const float dcBlocker = std::exp(-static_cast<float>(2.0 * kPi * 8.0)
        / static_cast<float>(limits_.sampleRate));
    for (std::size_t frame = 0u; frame < frameCount; ++frame) {
        while (nextNote < notes.size() && notes[nextNote].frame == frame) {
            std::size_t selected = voices_.size();
            for (std::size_t voice = 0u; voice < voices_.size(); ++voice) {
                if (!voices_[voice].active) {
                    selected = voice;
                    break;
                }
            }
            if (selected == voices_.size()) {
                selected = 0u;
                for (std::size_t voice = 1u; voice < voices_.size(); ++voice) {
                    if (voices_[voice].envelope < voices_[selected].envelope
                        || (voices_[voice].envelope == voices_[selected].envelope
                            && voices_[voice].age < voices_[selected].age)) {
                        selected = voice;
                    }
                }
            }

            const auto& note = notes[nextNote];
            const float normalizedVelocity = static_cast<float>(note.velocity) / 127.0F;
            const float centeredPosition = voices_.size() > 1u
                ? static_cast<float>(selected) / static_cast<float>(voices_.size() - 1u) * 2.0F - 1.0F
                : 0.0F;
            const float pan = centeredPosition * width * 0.72F;
            const std::size_t offFrame = note.durationFrames > frameCount - frame
                ? frameCount : frame + note.durationFrames;
            const std::uint32_t voiceSeed = genome.seed
                ^ (static_cast<std::uint32_t>(note.note) * 0x9E3779B9u)
                ^ static_cast<std::uint32_t>(nextNote * 0x85EBCA6Bu)
                ^ static_cast<std::uint32_t>(selected * 0xC2B2AE35u);
            voices_[selected].trigger(genome, limits_.sampleRate, ++ageCounter_,
                offFrame, note.note, normalizedVelocity, pan, voiceSeed);
            ++nextNote;
        }

        float left = 0.0F;
        float right = 0.0F;
        for (auto& voice : voices_) {
            if (!voice.active) continue;
            const float sample = voice.process(genome, frame, limits_.sampleRate);
            left += sample * voice.panLeft;
            right += sample * voice.panRight;
        }
        const float drive = 1.0F + genome.warmthDrive * 2.5F;
        const float saturatedLeft = std::tanh(left * drive * 0.78F);
        const float saturatedRight = std::tanh(right * drive * 0.78F);
        const float filteredLeft = saturatedLeft - dcInputLeft_ + dcBlocker * dcOutputLeft_;
        const float filteredRight = saturatedRight - dcInputRight_ + dcBlocker * dcOutputRight_;
        dcInputLeft_ = saturatedLeft;
        dcInputRight_ = saturatedRight;
        dcOutputLeft_ = filteredLeft;
        dcOutputRight_ = filteredRight;
        result.audio.samples[frame * 2u] = filteredLeft;
        result.audio.samples[frame * 2u + 1u] = filteredRight;
    }

    result.quality = evaluate(result.audio);
    return result;
}

InstrumentGenome InstrumentEngine::mutate(const InstrumentGenome& parent,
                                          float amount,
                                          std::uint32_t mutationSeed) noexcept {
    InstrumentGenome child = parent;
    XorShift32 rng(mutationSeed);
    const float depth = clampGene(std::isfinite(amount) ? amount : 0.0F);
    const auto perturb = [&rng, depth](float value) noexcept {
        return clampGene(value + rng.signedUnit() * depth);
    };
    child.seed = rng.next();
    child.brightness = perturb(parent.brightness);
    child.damping = perturb(parent.damping);
    child.inharmonicity = perturb(parent.inharmonicity);
    child.attackChaos = perturb(parent.attackChaos);
    child.bodyResonance = perturb(parent.bodyResonance);
    child.analogDrift = perturb(parent.analogDrift);
    child.warmthDrive = perturb(parent.warmthDrive);
    child.stereoSpread = perturb(parent.stereoSpread);
    return child;
}

InstrumentGenome InstrumentEngine::crossover(const InstrumentGenome& a,
                                             const InstrumentGenome& b,
                                             std::uint32_t childSeed) noexcept {
    XorShift32 rng(childSeed);
    const auto blend = [&rng](float left, float right) noexcept {
        const float amount = randomUnit(rng);
        return clampGene(left + (right - left) * amount);
    };
    InstrumentGenome child;
    child.seed = rng.next();
    child.archetype = (rng.next() & 1u) == 0u ? a.archetype : b.archetype;
    child.brightness = blend(a.brightness, b.brightness);
    child.damping = blend(a.damping, b.damping);
    child.inharmonicity = blend(a.inharmonicity, b.inharmonicity);
    child.attackChaos = blend(a.attackChaos, b.attackChaos);
    child.bodyResonance = blend(a.bodyResonance, b.bodyResonance);
    child.analogDrift = blend(a.analogDrift, b.analogDrift);
    child.warmthDrive = blend(a.warmthDrive, b.warmthDrive);
    child.stereoSpread = blend(a.stereoSpread, b.stereoSpread);
    return child;
}

QualityReport InstrumentEngine::evaluate(const AudioBuffer& audio) noexcept {
    QualityReport report;
    if (audio.channels != 2 || audio.sampleRate <= 0 || audio.samples.empty()
        || audio.samples.size() % 2u != 0u) {
        return report;
    }

    double squareSum = 0.0;
    double leftSquare = 0.0;
    double rightSquare = 0.0;
    double crossSum = 0.0;
    double dcSum = 0.0;
    for (std::size_t frame = 0u; frame < audio.frames(); ++frame) {
        const double left = static_cast<double>(audio.samples[frame * 2u]);
        const double right = static_cast<double>(audio.samples[frame * 2u + 1u]);
        if (!std::isfinite(left) || !std::isfinite(right)) return report;
        report.peak = std::max({report.peak, std::abs(left), std::abs(right)});
        squareSum += 0.5 * (left * left + right * right);
        leftSquare += left * left;
        rightSquare += right * right;
        crossSum += left * right;
        dcSum += 0.5 * (left + right);
    }
    const double count = static_cast<double>(audio.frames());
    report.rms = std::sqrt(squareSum / count);
    report.dcOffset = dcSum / count;
    const double correlationDenominator = std::sqrt(leftSquare * rightSquare);
    report.stereoCorrelation = correlationDenominator > 1.0e-15
        ? crossSum / correlationDenominator : 0.0;
    report.attackCentroidHz = spectralCentroid(audio, 0u);
    report.sustainCentroidHz = spectralCentroid(audio, audio.frames() / 2u);

    double score = 100.0;
    if (report.rms < 1.0e-4) score -= 70.0;
    else if (report.rms < 0.003) score -= 25.0;
    if (report.peak > 0.995) score -= std::min(35.0, (report.peak - 0.995) * 1000.0);
    if (std::abs(report.dcOffset) > 0.005) score -= std::min(30.0, std::abs(report.dcOffset) * 300.0);
    if (report.attackCentroidHz > 0.0 && report.sustainCentroidHz > 0.0
        && report.attackCentroidHz < report.sustainCentroidHz) score -= 8.0;
    if (report.stereoCorrelation < -0.05) score -= 12.0;
    report.fitness = clampScore(score);
    report.viable = report.rms >= 1.0e-4 && report.peak < 0.999
        && std::abs(report.dcOffset) < 0.03;
    return report;
}

} // namespace ventu::procedural
