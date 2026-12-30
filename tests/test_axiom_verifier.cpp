#include "axiom_verifier.hpp"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string_view>
#include <string>

namespace {

void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

ventu::AudioBuffer sine(int sampleRate, int channels, double peak, double seconds,
                        bool invertRight = false) {
    ventu::AudioBuffer audio;
    audio.sampleRate = sampleRate;
    audio.channels = channels;
    const auto frames = static_cast<std::size_t>(
        std::llround(static_cast<double>(sampleRate) * seconds));
    audio.samples.resize(frames * static_cast<std::size_t>(channels));
    for (std::size_t frame = 0u; frame < frames; ++frame) {
        const double time = static_cast<double>(frame) / static_cast<double>(sampleRate);
        const float sample = static_cast<float>(
            peak * std::sin(2.0 * 3.14159265358979323846 * 997.0 * time));
        for (int channel = 0; channel < channels; ++channel) {
            const bool invert = channel == 1 && invertRight;
            audio.samples[frame * static_cast<std::size_t>(channels)
                          + static_cast<std::size_t>(channel)] =
                invert ? -sample : sample;
        }
    }
    return audio;
}

void testShortOneShotDoesNotRequireLufs() {
    const auto audio = sine(48000, 1, 0.25, 0.02);
    const auto original = audio.samples;
    const auto profile = ventu::makeAxiomProfile(ventu::AxiomProfileKind::OneShot);
    const auto report = ventu::AxiomVerifier{}.adjudicate(audio, profile);

    require(report.valid, "a valid short one-shot must be measurable");
    require(report.compliant, "a short one-shot must not fail because integrated LUFS is unavailable");
    require(!report.integratedLufs.has_value(), "short one-shot must not invent integrated LUFS");
    require(!report.stereoPhaseApplicable, "mono audio must not be assigned a stereo phase result");
    require(audio.samples == original, "Axiom verification must not alter the source samples");
}

void testSpotifyProfileEnforcesExplicitLoudnessTarget() {
    const auto audio = sine(48000, 2, 0.12589254117941673, 2.0);
    const auto profile = ventu::makeAxiomProfile(
        ventu::AxiomProfileKind::SpotifyStreamingMaster);
    const auto report = ventu::AxiomVerifier{}.adjudicate(audio, profile);

    require(report.valid, "a valid streaming master must be measurable");
    require(report.integratedLufs.has_value(), "a two-second programme tone must produce integrated LUFS");
    require(std::abs(*report.integratedLufs - (-18.0)) < 0.05,
            "Axiom must preserve the calibrated ITU integrated loudness value");
    require(!report.compliant, "a -18 LUFS master must fail the explicit -14 LUFS Spotify profile");
    bool foundLoudnessFinding = false;
    for (const auto& finding : report.findings)
        foundLoudnessFinding = foundLoudnessFinding ||
            finding.code == "axiom.loudness.out_of_profile";
    require(foundLoudnessFinding, "the failed target must have a stable loudness diagnostic");
}

void testAntiPhaseIsMeasuredThroughMonoLoss() {
    const auto audio = sine(48000, 2, 0.25, 1.0, true);
    const auto profile = ventu::makeAxiomProfile(ventu::AxiomProfileKind::Loop);
    const auto report = ventu::AxiomVerifier{}.adjudicate(audio, profile);

    require(report.valid, "valid stereo audio must be measurable");
    require(report.stereoPhaseApplicable, "stereo phase must be measured for stereo audio");
    require(report.phase.phaseRisk, "an anti-phase window must be detected");
    require(report.signal.monoFoldDownAvailable &&
            report.signal.monoFoldDownRmsRatio < 0.01,
            "the measured mono fold-down must expose the cancellation");
    require(!report.compliant, "substantial mono cancellation must block release");
}

void testTruePeakAndInvalidInputAreExplicit() {
    const auto hot = sine(48000, 2, 1.1, 0.5);
    const auto profile = ventu::makeAxiomProfile(ventu::AxiomProfileKind::BeatMaster);
    const auto hotReport = ventu::AxiomVerifier{}.adjudicate(hot, profile);
    require(hotReport.valid && hotReport.truePeakAvailable,
            "true peak must be available for a structurally valid buffer");
    require(hotReport.truePeakDbtp > profile.truePeakCeilingDbtp,
            "hot audio must exceed the configured true-peak ceiling");
    require(!hotReport.compliant, "audio over the true-peak ceiling must be rejected");

    auto invalid = sine(48000, 2, 0.2, 0.5);
    invalid.samples[7] = std::numeric_limits<float>::quiet_NaN();
    const auto invalidReport = ventu::AxiomVerifier{}.adjudicate(invalid, profile);
    require(!invalidReport.valid && !invalidReport.compliant,
            "non-finite input must be rejected rather than converted to a pass");
}

void testProfileValidationAndJsonSerialization() {
    auto profile = ventu::makeAxiomProfile(ventu::AxiomProfileKind::Custom);
    profile.id = "axiom.custom \"test\"";
    profile.truePeakCeilingDbtp = 1.0;
    const auto invalid = ventu::AxiomVerifier{}.adjudicate(
        sine(48000, 2, 0.2, 0.5), profile);
    require(!invalid.valid, "an out-of-range profile must fail validation");

    profile = ventu::makeAxiomProfile(ventu::AxiomProfileKind::OneShot);
    const auto report = ventu::AxiomVerifier{}.adjudicate(
        sine(48000, 1, 0.2, 0.02), profile);
    const std::string json = ventu::serializeAxiomReport(report);
    require(json.find("\"schema\":\"ventusample.axiom-verifier.v1\"") != std::string::npos,
            "the serialized report must declare its versioned schema");
    require(json.find("\"compliant\":true") != std::string::npos,
            "the serialized report must preserve its verdict");
    require(json.find("\"integrated_lufs\":null") != std::string::npos,
            "unavailable optional measurements must serialize as JSON null");
    require(json.find("\"dynamic_range\":{") != std::string::npos,
            "the report must group crest and transient evidence under dynamic_range");
    require(json.find("\"true_peak_ceiling_dbtp\":") != std::string::npos,
            "the report must record the actual profile ceiling");
}

} // namespace

int main(int argc, char** argv) {
    if (argc == 2 && std::string_view(argv[1]) == "--emit-report") {
        const auto report = ventu::AxiomVerifier{}.adjudicate(
            sine(48000, 1, 0.2, 0.02),
            ventu::makeAxiomProfile(ventu::AxiomProfileKind::OneShot));
        if (!report.valid || !report.compliant) return EXIT_FAILURE;
        std::cout << ventu::serializeAxiomReport(report) << '\\n';
        return EXIT_SUCCESS;
    }
    testShortOneShotDoesNotRequireLufs();
    testSpotifyProfileEnforcesExplicitLoudnessTarget();
    testAntiPhaseIsMeasuredThroughMonoLoss();
    testTruePeakAndInvalidInputAreExplicit();
    testProfileValidationAndJsonSerialization();
    std::cout << "VentuSample Axiom Verifier tests passed.\n";
    return EXIT_SUCCESS;
}
