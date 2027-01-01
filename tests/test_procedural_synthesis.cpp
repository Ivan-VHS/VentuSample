#include "procedural_synthesis.hpp"
#include <algorithm>
#include <array>
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <cstdint>
#include <limits>
#include <vector>
using namespace ventu::synthesis;
int main() {
    const AudioFormat format{48000U, 2U, 256U};
    assert(format.isValid());
    assert(format.maxSamplesPerBlock() == 512U);
    assert((!AudioFormat{48000U, 0U, 256U}.isValid()));
    assert((AudioFormat{48000U, 33U, 256U}.maxSamplesPerBlock() == 0U));
    assert((!AudioFormat{48000U, 2U, 65537U}.isValid()));
    std::array<float, 8> interleaved{
        1.0F, -1.0F, 0.5F, -0.5F, 0.25F, -0.25F, 0.0F, 0.0F
    };
    AudioBlock block(interleaved, 4U, 2U);
    assert(block.isValid() && block.frames() == 4U && block.channels() == 2U);
    assert(block.applyGain(0.5F));
    assert(std::abs(interleaved[0] - 0.5F) < 1.0e-6F);
    assert(!block.applyGain(std::numeric_limits<float>::infinity()));
    interleaved[7] = std::numeric_limits<float>::quiet_NaN();
    const float unchanged = interleaved[0];
    assert(!block.applyGain(2.0F));
    assert(interleaved[0] == unchanged);
    block.clear();
    for (const float sample : block.samples()) assert(sample == 0.0F);
    AudioBlock invalid(std::span<float>{interleaved}.first(3U), 4U, 2U);
    assert(!invalid.isValid());
    AudioBlock emptyBlock(std::span<float>{interleaved}.first(0U), 0U, 2U);
    assert(!emptyBlock.isValid());
    for (const WaveformType waveform : {WaveformType::Sine, WaveformType::Sawtooth,
                                        WaveformType::Square, WaveformType::Triangle,
                                        WaveformType::WhiteNoise}) {
        PolyBlepOscillator first(12345U);
        PolyBlepOscillator second(12345U);
        first.setWaveform(waveform);
        second.setWaveform(waveform);
        assert(first.setSampleRate(48000U));
        assert(first.setFrequency(440.0F));
        assert(second.setFrequency(440.0F));
        std::array<float, 128> left{};
        std::array<float, 128> right{};
        first.process(left);
        second.process(right);
        for (std::size_t i = 0; i < left.size(); ++i) {
            assert(std::isfinite(left[i]));
            assert(left[i] == right[i]);
            assert(std::abs(left[i]) <= 1.01F);
        }
        assert(!first.setFrequency(std::numeric_limits<float>::quiet_NaN()));
        assert(!first.setFrequency(24000.0F));
    }

    PolyBlepOscillator baseline(6789U);
    PolyBlepOscillator guarded(6789U);
    baseline.setWaveform(WaveformType::Sine);
    guarded.setWaveform(WaveformType::Sine);
    guarded.setWaveform(static_cast<WaveformType>(255U));
    assert(baseline.setSampleRate(48000U));
    assert(guarded.setSampleRate(48000U));
    assert(baseline.setFrequency(330.0F));
    assert(guarded.setFrequency(330.0F));
    assert(baseline.nextSample() == guarded.nextSample());

    PolyBlepOscillator unsplit(4321U);
    PolyBlepOscillator split(4321U);
    unsplit.setWaveform(WaveformType::Sawtooth);
    split.setWaveform(WaveformType::Sawtooth);
    assert(unsplit.setSampleRate(48000U));
    assert(split.setSampleRate(48000U));
    assert(unsplit.setFrequency(997.0F));
    assert(split.setFrequency(997.0F));
    std::array<float, 128> wholeBlock{};
    std::array<float, 128> splitBlocks{};
    unsplit.process(wholeBlock);
    split.process(std::span<float>{splitBlocks}.first(64U));
    split.process(std::span<float>{splitBlocks}.subspan(64U));
    for (std::size_t i = 0; i < wholeBlock.size(); ++i) {
        assert(wholeBlock[i] == splitBlocks[i]);
    }
    split.reset();
    split.process(splitBlocks);
    for (std::size_t i = 0; i < wholeBlock.size(); ++i) {
        assert(wholeBlock[i] == splitBlocks[i]);
    }

    AdsrEnvelope envelope;
    const AdsrParameters adsr{0.00025F, 0.00025F, 0.5F, 0.00025F};
    assert(envelope.configure(8000U, adsr));
    envelope.triggerOn();
    assert(std::abs(envelope.nextSample() - 0.5F) < 1.0e-6F);
    assert(std::abs(envelope.nextSample() - 1.0F) < 1.0e-6F);
    assert(std::abs(envelope.nextSample() - 0.75F) < 1.0e-6F);
    assert(std::abs(envelope.nextSample() - 0.5F) < 1.0e-6F);
    assert(envelope.stage() == AdsrStage::Sustain);
    envelope.triggerOff();
    assert(std::abs(envelope.nextSample() - 0.25F) < 1.0e-6F);
    assert(envelope.nextSample() == 0.0F);
    assert(!envelope.isActive());
    assert(!envelope.configure(8000U, AdsrParameters{-1.0F, 0.1F, 0.5F, 0.1F}));
    AdsrEnvelope instantEnvelope;
    assert(instantEnvelope.configure(48000U, AdsrParameters{0.0F, 0.0F, 0.25F, 0.0F}));
    instantEnvelope.triggerOn();
    assert(instantEnvelope.stage() == AdsrStage::Sustain);
    assert(std::abs(instantEnvelope.nextSample() - 0.25F) < 1.0e-6F);
    instantEnvelope.triggerOff();
    assert(!instantEnvelope.isActive());
    assert(instantEnvelope.nextSample() == 0.0F);
    std::array<float, 4800> kickA{};
    std::array<float, 4800> kickB{};
    std::array<float, 4800> kickOtherSeed{};
    assert(renderKick(kickA, 48000U, {}, 9876U));
    assert(renderKick(kickB, 48000U, {}, 9876U));
    assert(renderKick(kickOtherSeed, 48000U, {}, 4321U));
    double peak = 0.0;
    bool hasSignal = false;
    bool seedChangesTransient = false;
    for (std::size_t i = 0; i < kickA.size(); ++i) {
        assert(std::isfinite(kickA[i]));
        assert(kickA[i] == kickB[i]);
        assert(std::abs(kickA[i]) <= 1.0F);
        peak = std::max(peak, std::abs(static_cast<double>(kickA[i])));
        hasSignal = hasSignal || std::abs(kickA[i]) > 1.0e-5F;
        seedChangesTransient = seedChangesTransient || kickA[i] != kickOtherSeed[i];
    }
    assert(hasSignal && peak > 0.01 && seedChangesTransient);
    std::vector<float> overLimit(static_cast<std::size_t>(48000U) * 10U + 1U);
    assert(!renderKick(overLimit, 48000U));
    std::array<float, 16> untouched{};
    untouched.fill(0.375F);
    assert(!renderKick(untouched, 48000U,
                       KickParameters{48.0F, 48000.0F, 1.5F, 1.0F, 0.06F}));
    for (const float sample : untouched) assert(sample == 0.375F);
    return 0;
}
