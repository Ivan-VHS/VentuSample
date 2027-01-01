#include "mastering.hpp"

#include <cmath>
#include <cstdint>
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

void testVentuCoreInputStageRunsBeforeTruePeakProtection() {
    ventu::AudioBuffer audio;
    audio.sampleRate = 48000;
    audio.channels = 2;
    audio.samples.resize(48000u * 2u);
    for (std::size_t frame = 0; frame < 48000u; ++frame) {
        const float value = static_cast<float>(0.28 +
            0.95 * std::sin(2.0 * 3.14159265358979323846 * 93.0 *
                            static_cast<double>(frame) / 48000.0));
        audio.samples[frame * 2u] = value;
        audio.samples[frame * 2u + 1u] = value;
    }

    ventu::MasteringOptions options;
    options.enabled = true;
    options.removeDc = false;
    options.highPassHz = 0;
    options.analogInputStageEnabled = true;
    options.analogInputHighPassHz = 20.0;
    options.analogInputDrive = 2.6;
    options.analogInputMix = 0.45;
    options.ceilingDbtp = -1.0;
    options.oversampling = 8u;

    const auto report = ventu::masterAudio(audio, options);
    require(report.valid && report.processed && report.analogInputStageApplied,
            "VentuCore analog input stage should be included in the existing mastering pass");
    require(report.analogInputDrive == 2.6 && report.analogInputMix == 0.45,
            "mastering receipt should preserve analog input-stage settings");
    require(report.outputTruePeakDbtp <= -0.99,
            "linked true-peak protection must remain the final output authority");
    for (std::size_t frame = 0; frame < audio.frames(); ++frame) {
        require(audio.samples[frame * 2u] == audio.samples[frame * 2u + 1u],
                "analog input stage must preserve linked stereo channels");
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

void testIntegratedLoudnessNormalization() {
    ventu::AudioBuffer audio;
    audio.sampleRate = 48000;
    audio.channels = 2;
    constexpr std::size_t frames = 48000u * 2u;
    audio.samples.resize(frames * 2u);
    for (std::size_t frame = 0u; frame < frames; ++frame) {
        const float value = static_cast<float>(0.10 * std::sin(
            2.0 * 3.14159265358979323846 * 997.0 *
            static_cast<double>(frame) / 48000.0));
        audio.samples[frame * 2u] = value;
        audio.samples[frame * 2u + 1u] = value;
    }

    ventu::MasteringOptions options;
    options.enabled = true;
    options.removeDc = false;
    options.highPassHz = 0;
    options.ceilingDbtp = -1.0;
    options.normalizeIntegratedLoudness = true;
    options.targetIntegratedLufs = -18.0;
    options.maxLoudnessGainDb = 9.0;
    const auto report = ventu::masterAudio(audio, options);

    require(report.valid && report.processed,
            "LUFS-enabled mastering should process a valid full mix");
    require(report.inputIntegratedLufs.has_value(),
            "mastering should report the pre-gain integrated LUFS");
    require(report.outputIntegratedLufs.has_value(),
            "mastering should report the post-limiter integrated LUFS");
    require(std::abs(*report.outputIntegratedLufs - options.targetIntegratedLufs) < 0.8,
            "a non-limited full mix should approach its integrated loudness target");
    require(report.appliedLoudnessGainDb > 0.0,
            "quiet full mix should receive bounded loudness compensation");
    require(report.outputTruePeakDbtp <= -0.99,
            "loudness compensation must remain under the true-peak ceiling");
}

void testIntegratedLoudnessReportedWithoutNormalization() {
    ventu::AudioBuffer audio;
    audio.sampleRate = 48000;
    audio.channels = 2;
    constexpr std::size_t frames = 48000u * 2u;
    audio.samples.resize(frames * 2u);
    for (std::size_t frame = 0u; frame < frames; ++frame) {
        const float value = static_cast<float>(0.20 * std::sin(
            2.0 * 3.14159265358979323846 * 997.0 *
            static_cast<double>(frame) / 48000.0));
        audio.samples[frame * 2u] = value;
        audio.samples[frame * 2u + 1u] = value;
    }

    ventu::MasteringOptions options;
    options.enabled = true;
    options.removeDc = false;
    options.highPassHz = 0;
    options.ceilingDbtp = -0.1;
    options.normalizeIntegratedLoudness = false;
    const auto report = ventu::masterAudio(audio, options);

    require(report.valid && report.processed,
            "read-only loudness reporting should not prevent mastering");
    require(report.inputIntegratedLufs.has_value() &&
            report.outputIntegratedLufs.has_value(),
            "input and output LUFS should be reported when normalization is disabled");
    require(std::abs(report.appliedLoudnessGainDb) < 1.0e-12,
            "disabled loudness normalization must not apply a loudness gain");
    require(std::abs(*report.inputIntegratedLufs - *report.outputIntegratedLufs) < 0.2,
            "a non-limited signal should retain its integrated loudness");
}

void testShortOneShotSkipsIntegratedLoudness() {
    ventu::AudioBuffer audio;
    audio.sampleRate = 48000;
    audio.channels = 2;
    constexpr std::size_t frames = 3840u;
    audio.samples.resize(frames * 2u);
    for (std::size_t frame = 0u; frame < frames; ++frame) {
        const float value = static_cast<float>(0.12 * std::sin(
            2.0 * 3.14159265358979323846 * 440.0 *
            static_cast<double>(frame) / 48000.0));
        audio.samples[frame * 2u] = value;
        audio.samples[frame * 2u + 1u] = value;
    }

    ventu::MasteringOptions options;
    options.enabled = true;
    options.removeDc = false;
    options.highPassHz = 0;
    options.normalizeIntegratedLoudness = true;
    const auto report = ventu::masterAudio(audio, options);

    require(report.valid && report.processed,
            "short one-shot should still receive peak-safe mastering");
    require(report.loudnessNormalizationSkipped,
            "short one-shot should explicitly skip integrated LUFS normalization");
    require(!report.inputIntegratedLufs.has_value() &&
            !report.outputIntegratedLufs.has_value(),
            "short one-shot must not fabricate integrated LUFS values");
    require(std::abs(report.appliedLoudnessGainDb) < 1.0e-12,
            "short one-shot must not receive LUFS-derived gain");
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
    require(manifest.find("\"signal_quality\"") != std::string::npos,
            "every generated file must carry a machine-readable final quality report");
    require(manifest.find("\"automatic_remediation\"") != std::string::npos,
            "every generated file must record bounded automatic remediation");
    require(manifest.find("\"status\": \"converged\"") != std::string::npos,
            "the generator must converge quality before writing a passing pack");
    require(manifest.find("\"loudness_standard\": \"ITU-R BS.1770-5\"") != std::string::npos,
            "mastered exports should declare the integrated loudness standard");
    require(manifest.find("\"integrated_lufs\": null") == std::string::npos,
            "multi-second mastered output should include an integrated LUFS value");

    std::ifstream waveFile(result.files.front(), std::ios::binary);
    require(static_cast<bool>(waveFile), "generated WAV should be readable");
    waveFile.seekg(34, std::ios::beg);
    unsigned char bitsLow = 0u;
    unsigned char bitsHigh = 0u;
    waveFile.read(reinterpret_cast<char*>(&bitsLow), 1);
    waveFile.read(reinterpret_cast<char*>(&bitsHigh), 1);
    const unsigned bitsPerSample = static_cast<unsigned>(bitsLow) |
        (static_cast<unsigned>(bitsHigh) << 8u);
    require(bitsPerSample == 24u, "native sample-pack export should write 24-bit PCM WAV");
    require(manifest.find("wav_pcm24_stereo") != std::string::npos,
            "manifest should accurately declare PCM24 stereo export");
    require(manifest.find("applied_loudness_gain_db") != std::string::npos,
            "mastering receipt should record applied loudness gain");

    std::filesystem::remove_all(output, ec);
}
} // namespace

int main() {
    testBypassIsReadOnly();
    testLookaheadTruePeakLimiter();
    testAdaaSaturationAddsHarmonicsAndPreservesStereo();
    testVentuCoreInputStageRunsBeforeTruePeakProtection();
    testSaturationBypassAndValidationAreTransactional();
    testDcAndHighPass();
    testInvalidInputDoesNotMutate();
    testIntegratedLoudnessNormalization();
    testIntegratedLoudnessReportedWithoutNormalization();
    testShortOneShotSkipsIntegratedLoudness();
    testPackExportRecordsMastering();
    std::cout << "VentuSample mastering tests passed.\n";
    return 0;
}
