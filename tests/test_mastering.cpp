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

void testIntegratedLoudnessNormalizationIsTruePeakSafe() {
    ventu::AudioBuffer audio;
    audio.sampleRate = 48000;
    audio.channels = 2;
    audio.samples.reserve(48000u * 2u * 2u);
    for (std::size_t frame = 0; frame < 48000u * 2u; ++frame) {
        const float sample = static_cast<float>(0.03 * std::sin(
            2.0 * 3.14159265358979323846 * 997.0 * static_cast<double>(frame) / 48000.0));
        audio.samples.push_back(sample);
        audio.samples.push_back(sample);
    }
    ventu::MasteringOptions options;
    options.enabled = true;
    options.removeDc = false;
    options.highPassHz = 0;
    options.ceilingDbtp = -1.0;
    options.oversampling = 8u;
    options.normalizeIntegratedLufs = true;
    options.targetIntegratedLufs = -20.0;
    options.maxIntegratedGainDb = 18.0;
    const auto report = ventu::masterAudio(audio, options);
    require(report.valid && report.processed, "LUFS-aware mastering should process valid audio");
    require(report.inputIntegratedLufs.has_value(), "input LUFS should be measured");
    require(report.outputIntegratedLufs.has_value(), "output LUFS should be measured");
    require(std::abs(*report.outputIntegratedLufs - options.targetIntegratedLufs) < 0.75,
            "unlimited material should land close to target LUFS");
    require(report.outputTruePeakDbtp <= -0.99, "LUFS gain must remain under true-peak ceiling");
    require(report.loudnessNormalizationGainDb > 0.0, "quiet input should receive bounded gain");
}

void testShortOneShotSkipsIntegratedLoudnessNormalization() {
    ventu::AudioBuffer audio;
    audio.sampleRate = 48000;
    audio.channels = 2;
    audio.samples.resize(12000u * 2u);
    for (std::size_t frame = 0; frame < 12000u; ++frame) {
        const float sample = static_cast<float>(0.1 * std::sin(
            2.0 * 3.14159265358979323846 * 180.0 * static_cast<double>(frame) / 48000.0));
        audio.samples[frame * 2u] = sample;
        audio.samples[frame * 2u + 1u] = sample;
    }
    ventu::MasteringOptions options;
    options.enabled = true;
    options.normalizeIntegratedLufs = true;
    const auto report = ventu::masterAudio(audio, options);
    require(report.valid, "short one-shot should still pass mastering");
    require(report.loudnessNormalizationSkipped, "sub-400ms audio should skip LUFS normalization");
    require(!report.inputIntegratedLufs.has_value(), "short one-shot must not invent LUFS");
}

void testMaximumQualityPackExport() {
    ventu::Parameters parameters;
    parameters.target = ventu::Target::Drums;
    parameters.sampleRate = 48000;
    parameters.lowPassHz = 18000;
    parameters.bpm = 120;
    parameters.bars = 1;
    parameters.variations = 1;
    parameters.studioMaximumQualityEnabled = true;
    const auto output = std::filesystem::temp_directory_path() / "ventusample-maximum-quality-pack";
    std::error_code ec;
    std::filesystem::remove_all(output, ec);
    const auto result = ventu::generatePack(parameters, output);
    require(static_cast<bool>(result), "maximum-quality sample pack should export");
    require(result.files.size() == 1u, "drum target should export one file");
    std::ifstream wav(result.files.front(), std::ios::binary);
    unsigned char header[44]{};
    wav.read(reinterpret_cast<char*>(header), sizeof(header));
    require(wav.good(), "PCM24 WAV header should be readable");
    const unsigned bitsPerSample = static_cast<unsigned>(header[34]) |
                                   (static_cast<unsigned>(header[35]) << 8u);
    require(bitsPerSample == 24u, "maximum-quality profile should export PCM24");
    require(header[20] == 1u && header[21] == 0u, "WAV should be integer PCM");
    std::ifstream manifestFile(output / "ventusample_manifest.json", std::ios::binary);
    const std::string manifest((std::istreambuf_iterator<char>(manifestFile)),
                               std::istreambuf_iterator<char>());
    require(manifest.find("ventu.maximum-studio-quality.v1") != std::string::npos,
            "manifest should name the quality profile");
    require(manifest.find("\"audio_format\": \"wav_pcm24_stereo\"") != std::string::npos,
            "manifest should declare PCM24");
    require(manifest.find("\"quality_gate\":") != std::string::npos,
            "file entry should include the quality audit");
    std::filesystem::remove_all(output, ec);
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
    testIntegratedLoudnessNormalizationIsTruePeakSafe();
    testShortOneShotSkipsIntegratedLoudnessNormalization();
    testMaximumQualityPackExport();
    testDcAndHighPass();
    testInvalidInputDoesNotMutate();
    testPackExportRecordsMastering();
    std::cout << "VentuSample mastering tests passed.\n";
    return 0;
}
