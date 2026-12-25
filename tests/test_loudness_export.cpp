#include "audio_loudness.hpp"
#include "generator.hpp"

#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>

namespace {
constexpr double kPi = 3.14159265358979323846;

void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

ventu::AudioBuffer makeTone(double amplitude, double frequency, std::size_t frames) {
    ventu::AudioBuffer audio;
    audio.sampleRate = 48000;
    audio.channels = 2;
    audio.samples.resize(frames * 2u);
    for (std::size_t frame = 0; frame < frames; ++frame) {
        const float value = static_cast<float>(amplitude * std::sin(
            2.0 * kPi * frequency * static_cast<double>(frame) / audio.sampleRate));
        audio.samples[frame * 2u] = value;
        audio.samples[frame * 2u + 1u] = value;
    }
    return audio;
}

void testIntegratedLufsTargetAndTruePeakGuard(const std::filesystem::path& root) {
    const auto directory = root / "target";
    std::filesystem::create_directories(directory);
    const auto input = makeTone(0.05, 440.0, 48000u);
    const auto inputLoudness = ventu::analyzeIntegratedLoudness(input);
    require(inputLoudness.valid && inputLoudness.integratedLufs.has_value(),
            "one second of audible material should produce integrated LUFS");

    ventu::WavExportOptions options;
    options.sampleFormat = ventu::WavSampleFormat::Float32;
    options.normalizeIntegratedLoudness = true;
    options.targetIntegratedLufs = -18.0;
    options.truePeakCeilingDbtp = -1.0;

    ventu::WavExportMetadata metadata;
    std::string error;
    const auto path = directory / "target-minus-18.wav";
    require(ventu::writeWave(path, input, error, options, &metadata),
            "LUFS-targeted Float32 WAV export should succeed");
    require(metadata.loudnessNormalizationApplied &&
            metadata.loudnessMeasurementAvailable &&
            !metadata.loudnessCeilingLimited,
            "export should report a measured and attainable LUFS target");

    const auto output = ventu::loadWave(path, error);
    require(error.empty(), "normalized Float32 WAV should round-trip");
    const auto outputLoudness = ventu::analyzeIntegratedLoudness(output);
    require(outputLoudness.valid && outputLoudness.integratedLufs.has_value(),
            "normalized output should retain measurable integrated loudness");
    require(std::abs(*outputLoudness.integratedLufs - options.targetIntegratedLufs) < 0.25,
            "attainable export should land close to its requested integrated LUFS");
    require(ventu::measure(output).interSamplePeakEstimate <=
                std::pow(10.0, options.truePeakCeilingDbtp / 20.0) + 1.0e-4,
            "LUFS normalization must respect its inter-sample peak ceiling");
    require(std::abs(metadata.inputIntegratedLufs - *inputLoudness.integratedLufs) < 1.0e-9,
            "export metadata should preserve the measured input loudness");
}

void testTruePeakCeilingTakesPriorityOverLufs(const std::filesystem::path& root) {
    const auto directory = root / "ceiling";
    std::filesystem::create_directories(directory);
    auto input = makeTone(0.0, 1000.0, 48000u);
    for (std::size_t frame = 0; frame < 240u; ++frame) {
        const float value = static_cast<float>(0.95 * std::sin(
            2.0 * kPi * 1000.0 * static_cast<double>(frame) / input.sampleRate));
        input.samples[frame * 2u] = value;
        input.samples[frame * 2u + 1u] = value;
    }

    const auto inputLoudness = ventu::analyzeIntegratedLoudness(input);
    require(inputLoudness.valid && inputLoudness.integratedLufs.has_value(),
            "short transient material must still have a valid gated loudness result");

    ventu::WavExportOptions options;
    options.sampleFormat = ventu::WavSampleFormat::Float32;
    options.normalizeIntegratedLoudness = true;
    options.targetIntegratedLufs = -10.0;
    options.truePeakCeilingDbtp = -1.0;

    ventu::WavExportMetadata metadata;
    std::string error;
    const auto path = directory / "ceiling-limited.wav";
    require(ventu::writeWave(path, input, error, options, &metadata),
            "ceiling-limited LUFS export should succeed");
    require(metadata.loudnessNormalizationApplied && metadata.loudnessCeilingLimited,
            "true-peak safety must limit an unattainable loudness target");
    require(metadata.loudnessOutputTruePeakDbtp <= -0.9,
            "reported post-gain true peak must remain at or below the ceiling");
    require(metadata.outputIntegratedLufs < options.targetIntegratedLufs - 1.0,
            "metadata must report that peak safety took priority over the LUFS target");
    const auto output = ventu::loadWave(path, error);
    require(error.empty(), "ceiling-limited output should round-trip");
    require(ventu::measure(output).interSamplePeakEstimate <=
                std::pow(10.0, options.truePeakCeilingDbtp / 20.0) + 1.0e-4,
            "actual exported signal must obey the true-peak ceiling");
}

void testSilentAndTooShortAudioSkipsLoudnessNormalization(
    const std::filesystem::path& root) {
    const auto directory = root / "skip";
    std::filesystem::create_directories(directory);
    ventu::AudioBuffer silent;
    silent.sampleRate = 48000;
    silent.channels = 2;
    silent.samples.assign(48000u * 2u, 0.0F);

    ventu::WavExportOptions options;
    options.sampleFormat = ventu::WavSampleFormat::Float32;
    options.normalizeIntegratedLoudness = true;

    ventu::WavExportMetadata metadata;
    std::string error;
    const auto path = directory / "silent.wav";
    require(ventu::writeWave(path, silent, error, options, &metadata),
            "silent audio should export without a loudness-analysis failure");
    require(metadata.loudnessNormalizationSkipped &&
            !metadata.loudnessNormalizationApplied &&
            !metadata.loudnessMeasurementAvailable,
            "silent audio should report a safe normalization skip");
    const auto output = ventu::loadWave(path, error);
    require(error.empty() && output.samples == silent.samples,
            "a skipped silent export must remain bit-identical");

    auto shortAudio = makeTone(0.1, 440.0, 4000u);
    metadata = {};
    require(ventu::writeWave(directory / "too-short.wav", shortAudio,
                             error, options, &metadata),
            "audio shorter than one loudness block should still export");
    require(metadata.loudnessNormalizationSkipped,
            "insufficient analysis duration should be reported as skipped");
}

void testConflictingAndInvalidLoudnessOptionsAreRejected(
    const std::filesystem::path& root) {
    const auto directory = root / "invalid";
    std::filesystem::create_directories(directory);
    const auto audio = makeTone(0.05, 440.0, 48000u);
    std::string error;
    ventu::WavExportOptions options;
    options.normalizeIntegratedLoudness = true;
    options.normalizePeak = true;
    require(!ventu::writeWave(directory / "conflict.wav", audio, error, options),
            "integrated LUFS and legacy peak normalization must not be combined");

    options.normalizePeak = false;
    options.targetIntegratedLufs = 3.0;
    require(!ventu::writeWave(directory / "invalid-target.wav", audio, error, options),
            "an out-of-range loudness target must be rejected");

    options.targetIntegratedLufs = -14.0;
    options.truePeakCeilingDbtp = -20.0;
    require(!ventu::writeWave(directory / "invalid-ceiling.wav", audio, error, options),
            "an out-of-range true-peak ceiling must be rejected");
}
}

int main() {
    const auto root = std::filesystem::temp_directory_path()
        / "ventusample-loudness-export-tests";
    std::error_code error;
    std::filesystem::remove_all(root, error);
    error.clear();
    std::filesystem::create_directories(root, error);
    require(!error, "test output directory should be created");

    testIntegratedLufsTargetAndTruePeakGuard(root);
    testTruePeakCeilingTakesPriorityOverLufs(root);
    testSilentAndTooShortAudioSkipsLoudnessNormalization(root);
    testConflictingAndInvalidLoudnessOptionsAreRejected(root);

    std::filesystem::remove_all(root, error);
    std::cout << "VentuSample loudness export tests passed.\n";
    return 0;
}
