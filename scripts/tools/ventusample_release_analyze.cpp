#include "generator.hpp"
#include "sample_quality.hpp"
#include "wav_probe.hpp"

#include <cmath>
#include <cstdint>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>

namespace {

void writeJsonString(std::ostream& output, const std::string& value)
{
    output << '"';
    for (const unsigned char byte : value) {
        switch (byte) {
            case '"': output << "\\\""; break;
            case '\\': output << "\\\\"; break;
            case '\b': output << "\\b"; break;
            case '\f': output << "\\f"; break;
            case '\n': output << "\\n"; break;
            case '\r': output << "\\r"; break;
            case '\t': output << "\\t"; break;
            default:
                if (byte < 0x20u) {
                    output << "\\u00" << std::hex << std::setw(2) << std::setfill('0')
                           << static_cast<unsigned>(byte) << std::dec << std::setfill(' ');
                } else {
                    output << static_cast<char>(byte);
                }
        }
    }
    output << '"';
}

void writeJsonNumber(std::ostream& output, double value)
{
    if (!std::isfinite(value)) {
        output << "null";
        return;
    }
    output << std::setprecision(17) << value;
}

void writeFailure(const char* code, const std::string& message)
{
    std::cout << "{\"schema\":\"ventusample.native-sample-analysis.v1\","
              << "\"valid\":false,\"error_code\":";
    writeJsonString(std::cout, code);
    std::cout << ",\"message\":";
    writeJsonString(std::cout, message);
    std::cout << "}\n";
}

} // namespace

int main(int argc, char** argv)
{
    if (argc != 2) {
        writeFailure("invalid_arguments", "usage: ventusample_release_analyze <audio.wav>");
        return 64;
    }

    const std::filesystem::path path(argv[1]);
    ventu::audio::WavProbeOptions probeOptions;
    probeOptions.maxChunks = 4096u;
    probeOptions.maxFileBytes = 128u * 1024u * 1024u;
    probeOptions.requireExactRiffSize = true;

    const auto probe = ventu::audio::probeWav(path, probeOptions);
    if (!probe) {
        writeFailure(ventu::audio::wavProbeCodeName(probe.code), probe.message);
        return 2;
    }

    std::string loadError;
    const auto audio = ventu::loadWave(path, loadError);
    if (audio.samples.empty()) {
        writeFailure("native_decode_failed", loadError.empty()
            ? "native WAV decoder returned an empty buffer" : loadError);
        return 2;
    }

    const auto report = ventu::analyzeSampleQuality(audio);
    if (!report.valid) {
        writeFailure("native_quality_analysis_failed", report.message);
        return 2;
    }

    const auto sampleCount = static_cast<double>(report.frames) *
                             static_cast<double>(report.channels);
    const auto clippedSamples = static_cast<std::uint64_t>(
        std::llround(report.clippingRatio * sampleCount));

    std::cout << "{"
              << "\"schema\":\"ventusample.native-sample-analysis.v1\","
              << "\"valid\":true,"
              << "\"wav\":{"
              << "\"encoding\":";
    writeJsonString(std::cout,
        probe.info.encoding == ventu::audio::WavEncoding::PcmInteger ? "pcm" : "float");
    std::cout << ",\"container\":\"wav\","
              << "\"sample_rate_hz\":" << probe.info.sampleRate << ','
              << "\"channels\":" << probe.info.channels << ','
              << "\"bit_depth\":" << probe.info.bitsPerSample << ','
              << "\"frames\":" << probe.info.totalFrames << ','
              << "\"data_bytes\":" << probe.info.dataBytes << ','
              << "\"file_bytes\":" << probe.info.fileBytes << ','
              << "\"duration_seconds\":";
    writeJsonNumber(std::cout, probe.info.durationSeconds);
    std::cout << "},\"analysis\":{"
              << "\"valid\":true,"
              << "\"passed\":" << (report.passed ? "true" : "false") << ','
              << "\"converged\":" << (report.converged ? "true" : "false") << ','
              << "\"round_safety_cap_reached\":"
              << (report.roundSafetyCapReached ? "true" : "false") << ','
              << "\"rounds_executed\":" << report.roundsExecuted << ','
              << "\"technical_score\":" << report.technicalScore << ','
              << "\"grade\":";
    writeJsonString(std::cout, ventu::toString(report.grade));
    std::cout << ",\"sample_peak_dbfs\":";
    writeJsonNumber(std::cout, report.samplePeakDbfs);
    std::cout << ",\"true_peak_estimate_dbtp\":";
    writeJsonNumber(std::cout, report.truePeakDbtp);
    std::cout << ",\"rms_dbfs\":";
    writeJsonNumber(std::cout, report.rmsDbfs);
    std::cout << ",\"dc_offset_linear\":";
    writeJsonNumber(std::cout, report.dcOffset);
    std::cout << ",\"clipped_samples\":" << clippedSamples
              << ",\"clipping_ratio\":";
    writeJsonNumber(std::cout, report.clippingRatio);
    std::cout << ",\"stereo_correlation\":";
    if (report.stereoCorrelationValid) {
        writeJsonNumber(std::cout, report.stereoCorrelation);
    } else {
        std::cout << "null";
    }
    std::cout << ",\"mono_fold_down_rms_ratio\":";
    if (report.monoFoldDownAvailable) {
        writeJsonNumber(std::cout, report.monoFoldDownRmsRatio);
    } else {
        std::cout << "null";
    }
    std::cout << ",\"integrated_lufs\":";
    if (report.integratedLufs.has_value()) {
        writeJsonNumber(std::cout, *report.integratedLufs);
    } else {
        std::cout << "null";
    }
    std::cout << ",\"issues\":[";
    for (std::size_t index = 0u; index < report.issues.size(); ++index) {
        if (index != 0u) std::cout << ',';
        const auto& issue = report.issues[index];
        std::cout << "{\"code\":";
        writeJsonString(std::cout, issue.code);
        std::cout << ",\"severity\":";
        writeJsonString(std::cout, ventu::toString(issue.severity));
        std::cout << ",\"dimension\":";
        writeJsonString(std::cout, issue.dimension);
        std::cout << ",\"message\":";
        writeJsonString(std::cout, issue.message);
        std::cout << '}';
    }
    std::cout << "]}}\n";
    return report.converged && !report.roundSafetyCapReached ? 0 : 3;
}
