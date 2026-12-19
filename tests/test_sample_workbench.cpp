#include "sample_workbench.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

namespace {
void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

ventu::AudioSuiteBuffer makeSource(std::size_t frames = 48000u) {
    ventu::AudioSuiteBuffer source;
    source.sampleRate = 48000;
    source.left.resize(frames);
    source.right.resize(frames);
    for (std::size_t frame = 0u; frame < frames; ++frame) {
        const float base = 0.12F * std::sin(
            2.0F * 3.14159265F * 220.0F * static_cast<float>(frame) / 48000.0F);
        source.left[frame] = base;
        source.right[frame] = base;
    }
    return source;
}

void addImpulse(ventu::AudioSuiteBuffer& source, std::size_t frame, float value = 0.9F) {
    for (std::size_t offset = 0u; offset < 24u && frame + offset < source.frames(); ++offset) {
        const float envelope = 1.0F - static_cast<float>(offset) / 24.0F;
        source.left[frame + offset] += value * envelope;
        source.right[frame + offset] += value * envelope;
    }
}

void testAnalysisReportsSignalBandsAndPhase() {
    auto source = makeSource();
    addImpulse(source, 1200u);
    ventu::sample_workbench::AnalysisReport report;
    std::string error;
    require(ventu::sample_workbench::analyzeSample(source, report, error),
            "valid source must be analyzed");
    require(report.frames == source.frames(), "analysis must report source frame count");
    require(report.peakDbfs > -2.0, "analysis must report the transient peak");
    require(report.rmsDbfs < report.peakDbfs, "RMS must not exceed signal peak");
    require(report.stereoCorrelationValid &&
            std::abs(report.stereoCorrelation - 1.0) < 1.0e-5,
            "dual-mono sample must report in-phase correlation");
    require(!report.advisories.empty(), "analysis must return actionable listening notes");

    source.right[2000u] = -source.left[2000u];
    require(ventu::sample_workbench::analyzeSample(source, report, error),
            "analysis must accept phase-varied stereo");
}

void testTransientGridMicroAndAsymmetricMaps() {
    auto source = makeSource();
    addImpulse(source, 1000u);
    addImpulse(source, 13000u);
    addImpulse(source, 27000u);

    ventu::sample_workbench::ChopOptions options;
    options.mode = ventu::sample_workbench::ChopMode::Transient;
    options.bpm = 60;
    options.bars = 1;
    options.minSliceMs = 35;
    ventu::sample_workbench::ChopMap transient;
    std::string error;
    require(ventu::sample_workbench::buildChopMap(source, options, transient, error),
            "transient detection must produce a chop map");
    require(!transient.slices.empty() && transient.slices.size() <= 64u,
            "transient map must remain bounded");
    for (const auto& slice : transient.slices) {
        require(slice.startFrame < slice.endFrame && slice.endFrame <= source.frames(),
                "transient slices must be valid source ranges");
    }

    options.mode = ventu::sample_workbench::ChopMode::Grid;
    options.divisionsPerBar = 16;
    ventu::sample_workbench::ChopMap grid;
    require(ventu::sample_workbench::buildChopMap(source, options, grid, error),
            "grid chopping must succeed");
    require(grid.slices.size() == 16u, "one-bar grid must produce 16 slices");

    options.mode = ventu::sample_workbench::ChopMode::Micro;
    options.microSliceMs = 50;
    ventu::sample_workbench::ChopMap micro;
    require(ventu::sample_workbench::buildChopMap(source, options, micro, error),
            "micro chopping must succeed");
    require(micro.slices.size() == 20u, "50 ms micro-chops of one second must produce 20 slices");

    options.mode = ventu::sample_workbench::ChopMode::Asymmetric;
    ventu::sample_workbench::ChopMap asymmetric;
    require(ventu::sample_workbench::buildChopMap(source, options, asymmetric, error),
            "asymmetric chopping must succeed");
    require(asymmetric.slices.size() > 8u && asymmetric.slices.size() < 16u,
            "asymmetric map must create uneven slice lengths");
}

void testDeterministicRenderAndEffects() {
    auto source = makeSource();
    addImpulse(source, 1200u);
    addImpulse(source, 13000u);
    addImpulse(source, 27000u);

    ventu::sample_workbench::ChopOptions chop;
    chop.mode = ventu::sample_workbench::ChopMode::Grid;
    chop.bpm = 60;
    chop.maxSlices = 16;
    ventu::sample_workbench::ChopMap map;
    std::string error;
    require(ventu::sample_workbench::buildChopMap(source, chop, map, error),
            "render fixture chop map must be built");

    const std::vector<std::size_t> sequence{0u, 2u, 1u, 3u, 4u, 6u, 5u, 7u};
    ventu::sample_workbench::RenderOptions options;
    options.bpm = 120;
    options.pitchSemitones = 5;
    options.groove.sampleSwingPercent = 57;
    options.highPassHz = 20;
    options.monoBelowHz = 120;
    options.halfSpeedBlendPercent = 20;
    options.gateEnabled = true;
    options.gateSubdivisionsPerBeat = 4;
    options.gateOpenPercent = 70;
    options.tapeStopTailPercent = 15;

    ventu::AudioSuiteBuffer first;
    ventu::AudioSuiteBuffer second;
    require(ventu::sample_workbench::renderChopSequence(
                source, map, sequence, options, first, error),
            "valid sequence must render");
    require(ventu::sample_workbench::renderChopSequence(
                source, map, sequence, options, second, error),
            "identical sequence must render again");
    require(first.frames() == second.frames() && first.left == second.left &&
            first.right == second.right,
            "same source, chop map and options must render bit-identically");
    require(first.frames() == 8u * 6000u,
            "eight sixteenth-note slots at 120 BPM must produce two beats");
    require(first.left.back() == 0.0F && first.right.back() == 0.0F,
            "tape-stop tail must finish at silence");
}


void testPerLaneMpcGrooveOffsets() {
    ventu::sample_workbench::GrooveProfile profile;
    std::int64_t kickOffset = -1;
    std::int64_t hatOffset = -1;
    std::int64_t snareOffset = 0;
    std::string error;
    require(ventu::sample_workbench::laneOffsetFrames(
                48000, 120, 1u, ventu::sample_workbench::GrooveLane::Kick,
                profile, kickOffset, error),
            "kick groove offset must be calculated");
    require(ventu::sample_workbench::laneOffsetFrames(
                48000, 120, 1u, ventu::sample_workbench::GrooveLane::Hats,
                profile, hatOffset, error),
            "hat groove offset must be calculated");
    require(ventu::sample_workbench::laneOffsetFrames(
                48000, 120, 0u, ventu::sample_workbench::GrooveLane::Snare,
                profile, snareOffset, error),
            "snare offset must be calculated");
    require(kickOffset == 120 && hatOffset == 960,
            "MPC lanes must retain distinct timing offsets");
    require(snareOffset == 240,
            "snare drag must convert milliseconds into sample frames");

    profile.hatSwingPercent = 62;
    require(!ventu::sample_workbench::laneOffsetFrames(
                48000, 120, 1u, ventu::sample_workbench::GrooveLane::Hats,
                profile, hatOffset, error),
            "out-of-range hat swing must be rejected");
}

void testLowEndGuardAndInvalidInputs() {
    ventu::AudioSuiteBuffer source;
    source.sampleRate = 48000;
    source.left.resize(48000u);
    source.right.resize(48000u);
    for (std::size_t frame = 0u; frame < source.frames(); ++frame) {
        const double phase = 2.0 * 3.141592653589793 * 32.0 *
                             static_cast<double>(frame) / 48000.0;
        const double upperPhase = 2.0 * 3.141592653589793 * 1000.0 *
                                  static_cast<double>(frame) / 48000.0;
        const float sub = static_cast<float>(0.2 * std::sin(phase));
        const float upper = static_cast<float>(0.1 * std::sin(upperPhase));
        source.left[frame] = sub + upper;
        source.right[frame] = -sub + upper;
    }
    const auto before = source;
    std::string error;
    require(ventu::sample_workbench::applyLowEndGuard(source, 0, 120, error),
            "mono low-end guard must accept a valid cutoff");
    double beforeDifference = 0.0;
    double afterDifference = 0.0;
    for (std::size_t frame = 0u; frame < source.frames(); ++frame) {
        beforeDifference += std::abs(static_cast<double>(
            before.left[frame] - before.right[frame]));
        afterDifference += std::abs(static_cast<double>(
            source.left[frame] - source.right[frame]));
    }
    require(afterDifference < beforeDifference * 0.2,
            "mono low-end guard must substantially reduce opposite-polarity low content");
    require(!ventu::sample_workbench::applyLowEndGuard(source, 400, 120, error),
            "unsupported high-pass frequency must be rejected");

    auto silence = makeSource(48000u);
    std::fill(silence.left.begin(), silence.left.end(), 0.0F);
    std::fill(silence.right.begin(), silence.right.end(), 0.0F);
    ventu::sample_workbench::ChopOptions options;
    options.mode = ventu::sample_workbench::ChopMode::Transient;
    ventu::sample_workbench::ChopMap map;
    require(ventu::sample_workbench::buildChopMap(silence, options, map, error),
            "silent source must produce a safe fallback chop");
    require(map.usedTransientFallback && map.slices.size() == 1u,
            "silent source must report a one-slice transient fallback");
}
} // namespace

int main() {
    testAnalysisReportsSignalBandsAndPhase();
    testTransientGridMicroAndAsymmetricMaps();
    testDeterministicRenderAndEffects();
    testPerLaneMpcGrooveOffsets();
    testLowEndGuardAndInvalidInputs();
    std::cout << "VentuSample sample workbench tests passed.\n";
    return EXIT_SUCCESS;
}
