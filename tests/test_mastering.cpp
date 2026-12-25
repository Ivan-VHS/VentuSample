#include "mastering.hpp"

#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <limits>
#include <string>

namespace {
void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << message << '\n';
        std::exit(1);
    }
}

double toneAmplitude(const ventu::AudioBuffer& audio, double frequencyHz,
                     std::size_t channel = 0u) {
    double real = 0.0;
    double imaginary = 0.0;
    for (std::size_t frame = 0; frame < audio.frames(); ++frame) {
        const double phase = 2.0 * 3.14159265358979323846 * frequencyHz
            * static_cast<double>(frame) / static_cast<double>(audio.sampleRate);
        const double sample = static_cast<double>(
            audio.samples[frame * static_cast<std::size_t>(audio.channels) + channel]);
        real += sample * std::cos(phase);
        imaginary -= sample * std::sin(phase);
    }
    return audio.frames() > 0u
        ? 2.0 * std::hypot(real, imaginary) / static_cast<double>(audio.frames())
        : 0.0;
}

void testBypassIsReadOnly() {
    ventu::AudioBuffer audio;
    audio.sampleRate = 48000;
    audio.channels = 2;
    audio.samples = {0.25F, -0.25F, 0.5F, -0.5F};
    const auto original = audio.samples;

    const auto report = ventu::masterAudio(audio, {});
    require(report.valid && !report.processed, "bypass should return a valid non-processed report");
    require(audio.samples == original, "bypass must not mutate the input");
}

void testLookaheadTruePeakLimiter() {
    ventu::AudioBuffer audio;
    audio.sampleRate = 48000;
    audio.channels = 2;
    audio.samples.assign(48000u * 2u, 0.0F);
    for (std::size_t frame = 0; frame < 48000u; ++frame) {
        const float value = static_cast<float>(1.4 * std::sin(
            2.0 * 3.14159265358979323846 * 997.0 * static_cast<double>(frame) / 48000.0));
        audio.samples[frame * 2u] = value;
        audio.samples[frame * 2u + 1u] = value;
    }

    ventu::MasteringOptions options;
    options.enabled = true;
    options.removeDc = false;
    options.highPassHz = 0;
    options.ceilingDbtp = -1.0;
    options.lookaheadMs = 5.0;
    options.releaseMs = 80.0;
    options.oversampling = 4;
    const auto report = ventu::masterAudio(audio, options);

    require(report.valid && report.processed, "enabled mastering should process valid audio");
    require(report.outputTruePeakDbtp <= -0.99, "true peak should remain at or below its ceiling");
    require(report.outputSamplePeak < report.inputSamplePeak, "limiter should reduce excessive sample peaks");
    require(report.maxGainReductionDb > 0.0, "limiter should report gain reduction");
    for (std::size_t frame = 0; frame < audio.frames(); ++frame) {
        require(audio.samples[frame * 2u] == audio.samples[frame * 2u + 1u],
                "linked limiter must preserve identical stereo channels");
    }
}

void testAdaaSaturationAddsHarmonicsAndPreservesStereo() {
    ventu::AudioBuffer audio;
    audio.sampleRate = 48000;
    audio.channels = 2;
    audio.samples.resize(48000u * 2u);
    for (std::size_t frame = 0; frame < 48000u; ++frame) {
        const float value = static_cast<float>(0.60 * std::sin(
            2.0 * 3.14159265358979323846 * 1000.0
            * static_cast<double>(frame) / 48000.0));
        audio.samples[frame * 2u] = value;
        audio.samples[frame * 2u + 1u] = value;
    }

    ventu::MasteringOptions options;
    options.enabled = true;
    options.removeDc = false;
    options.highPassHz = 0;
    options.ceilingDbtp = -0.1;
    options.oversampling = 8u;
    options.saturationDrive = 3.0;
    options.saturationMix = 1.0;

    const auto report = ventu::masterAudio(audio, options);
    require(report.valid && report.processed && report.saturationApplied,
            "ADAA saturation should be included in a successful mastering pass");
    require(report.saturationDrive == 3.0 && report.saturationMix == 1.0,
            "mastering report should record the applied saturation settings");
    require(toneAmplitude(audio, 3000.0) > 0.005,
            "soft saturation should create measurable upper harmonics");
    require(report.outputTruePeakDbtp <= -0.09,
            "the final true-peak stage must still enforce its configured ceiling");
    for (std::size_t frame = 0; frame < audio.frames(); ++frame) {
        require(audio.samples[frame * 2u] == audio.samples[frame * 2u + 1u],
                "ADAA saturation must preserve identical stereo channels");
    }
}

void testSaturationBypassAndValidationAreTransactional() {
    ventu::AudioBuffer reference;
    reference.sampleRate = 48000;
    reference.channels = 2;
    reference.samples.resize(4096u * 2u);
    for (std::size_t frame = 0; frame < 4096u; ++frame) {
        const float value = static_cast<float>(0.4 * std::sin(
            2.0 * 3.14159265358979323846 * 440.0
            * static_cast<double>(frame) / 48000.0));
        reference.samples[frame * 2u] = value;
        reference.samples[frame * 2u + 1u] = value;
    }

    auto untouched = reference;
    ventu::MasteringOptions bypass;
    bypass.enabled = true;
    bypass.removeDc = false;
    bypass.highPassHz = 0;
    bypass.saturationMix = 0.0;
    bypass.saturationDrive = 8.0;
    const auto bypassReport = ventu::masterAudio(untouched, bypass);
    require(bypassReport.valid && !bypassReport.saturationApplied,
            "zero saturation mix must keep the waveshaper bypassed");
    require(untouched.samples == reference.samples,
            "zero-mix saturation must not alter the signal");

    auto invalid = reference;
    const auto original = invalid.samples;
    ventu::MasteringOptions bad;
    bad.enabled = true;
    bad.saturationMix = 1.01;
    const auto badReport = ventu::masterAudio(invalid, bad);
    require(!badReport.valid, "out-of-range saturation mix must be rejected");
    require(invalid.samples == original,
            "invalid saturation settings must not mutate the input buffer");
}

void testDcAndHighPass() {
    ventu::AudioBuffer audio;
    audio.sampleRate = 48000;
    audio.channels = 2;
    audio.samples.reserve(48000u * 2u);
    for (std::size_t frame = 0; frame < 48000u; ++frame) {
        const float value = static_cast<float>(0.25 + 0.2 * std::sin(
            2.0 * 3.14159265358979323846 * 50.0 * static_cast<double>(frame) / 48000.0));
        audio.samples.push_back(value);
        audio.samples.push_back(value * 0.8F);
    }

    ventu::MasteringOptions options;
    options.enabled = true;
    options.highPassHz = 200;
    options.ceilingDbtp = -1.0;
    const auto report = ventu::masterAudio(audio, options);

    require(report.valid, "DC/high-pass processing should succeed");
    require(report.inputDcOffset > 0.1, "input DC offset should be measured");
    require(report.outputDcOffset < 0.002, "DC removal should center both channels");
    require(report.outputRms < report.inputRms * 0.2, "high-pass should attenuate the sub-cutoff tone");
}

void testInvalidInputDoesNotMutate() {
    ventu::AudioBuffer audio;
    audio.sampleRate = 48000;
    audio.channels = 2;
    audio.samples = {0.2F, std::numeric_limits<float>::quiet_NaN()};
    const auto originalSize = audio.samples.size();

    ventu::MasteringOptions options;
    options.enabled = true;
    const auto report = ventu::masterAudio(audio, options);
    require(!report.valid, "non-finite input must be rejected");
    require(audio.samples.size() == originalSize && std::isnan(audio.samples[1]),
            "failed processing must leave the source buffer untouched");
}

void testPackExportRecordsMastering() {
    ventu::Parameters parameters;
    parameters.target = ventu::Target::Drums;
    parameters.sampleRate = 22050;
    parameters.lowPassHz = 10000;
    parameters.bpm = 120;
    parameters.bars = 1;
    parameters.variations = 1;

    parameters.masteringEnabled = true;
    const auto output = std::filesystem::temp_directory_path() / "ventusample-mastering-pack";
    std::error_code ec;
    std::filesystem::remove_all(output, ec);

    const auto result = ventu::generatePack(parameters, output);
    require(static_cast<bool>(result), "mastered sample pack should export");
    require(result.files.size() == 1u, "drum target should export one file");

    std::ifstream manifestFile(output / "ventusample_manifest.json", std::ios::binary);
    const std::string manifest((std::istreambuf_iterator<char>(manifestFile)),
                               std::istreambuf_iterator<char>());
    require(manifest.find("linked-lookahead-true-peak-v1") != std::string::npos,
            "manifest should record the mastering algorithm");
    require(manifest.find("adaa-tanh-first-order-v1") != std::string::npos,
            "mastered pack manifest should record the ADAA saturation algorithm");
    require(manifest.find("\"saturation_mix\"") != std::string::npos,
            "mastered pack manifest should record its saturation mix");
    require(manifest.find("\"true_peak_dbtp\"") != std::string::npos,
            "each mastered output should include its estimated true peak");
    require(manifest.find("\"max_gain_reduction_db\"") != std::string::npos,
            "each mastered output should include limiter gain reduction");
    require(manifest.find("\"loudness_standard\": \"ITU-R BS.1770-5\"") != std::string::npos,
            "mastered exports should declare the integrated loudness standard");
    require(manifest.find("\"integrated_lufs\": null") == std::string::npos,
            "multi-second mastered output should include an integrated LUFS value");

    std::filesystem::remove_all(output, ec);
}
} // namespace

int main() {
    testBypassIsReadOnly();
    testLookaheadTruePeakLimiter();
    testAdaaSaturationAddsHarmonicsAndPreservesStereo();
    testSaturationBypassAndValidationAreTransactional();
    testDcAndHighPass();
    testInvalidInputDoesNotMutate();
    testPackExportRecordsMastering();
    std::cout << "VentuSample mastering tests passed.\n";
    return 0;
}
