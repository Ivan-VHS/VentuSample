#include "audio_script.hpp"

#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

#ifndef VENTU_SOURCE_DIR
#define VENTU_SOURCE_DIR "."
#endif

namespace {

void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

const char* validScript() {
    return R"vas(audio "G-Unit 93" {
    chain {
        plugin "strange-quark" {
            amount = 0.62;
            tone = 0.78;
            rate = 0.24;
            mix = 0.71;
        }
        plugin "coherence-meter" {
        }
    }
}
)vas";
}

ventu::AudioBuffer fixture() {
    ventu::AudioBuffer audio;
    audio.sampleRate = 48000;
    audio.channels = 2;
    audio.samples.resize(2048u * 2u);
    for (std::size_t frame = 0u; frame < 2048u; ++frame) {
        const float sample = static_cast<float>(
            0.2 * std::sin(static_cast<double>(frame) * 0.071));
        audio.samples[frame * 2u] = sample;
        audio.samples[frame * 2u + 1u] = sample * 0.9f;
    }
    return audio;
}

void testCompileAndDefaultParameters() {
    ventu::AudioScriptProgram program;
    ventu::AudioScriptDiagnostic diagnostic;
    require(ventu::compileAudioScript(validScript(), program, diagnostic),
            "a valid offline audio script should compile");
    require(program.name == "G-Unit 93", "script name should be retained");
    require(program.chain.size() == 2u, "both plugin steps should be retained");
    require(program.chain[0].pluginId == "strange-quark",
            "plugin names should resolve to canonical IDs");
    require(std::abs(program.chain[0].parameters.amount - 0.62) < 1e-12,
            "explicit amount should be parsed");
    require(std::abs(program.chain[0].parameters.mix - 0.71) < 1e-12,
            "explicit wet/dry mix should be parsed");

    const auto* defaults = ventu::findQuantumAudioPlugin("coherence-meter");
    require(defaults != nullptr, "default fixture plugin should exist");
    require(std::abs(program.chain[1].parameters.amount - defaults->defaults.amount) < 1e-12,
            "omitted parameters should inherit catalogue defaults");
    require(std::abs(program.chain[1].parameters.mix - defaults->defaults.mix) < 1e-12,
            "all omitted controls should inherit catalogue defaults");
}

void testOfflineTransactionalExecution() {
    ventu::AudioScriptProgram program;
    ventu::AudioScriptDiagnostic diagnostic;
    require(ventu::compileAudioScript(validScript(), program, diagnostic),
            "execution fixture should compile");

    auto audio = fixture();
    const auto initialSize = audio.samples.size();
    const auto report = ventu::executeAudioScript(program, audio);
    require(report.success, "a valid audio script should process successfully");
    require(report.completedSteps == 2u, "both DSP operations should complete");
    require(report.processedPluginIds.size() == 2u,
            "the processing report should retain the executed module order");
    require(audio.samples.size() == initialSize,
            "offline processing should preserve the buffer shape");
}

void expectCompileFailure(const std::string& source, const char* expectedCode) {
    ventu::AudioScriptProgram output;
    output.name = "stale";
    output.chain.push_back({"stale-plugin", {}});
    ventu::AudioScriptDiagnostic diagnostic;
    require(!ventu::compileAudioScript(source, output, diagnostic),
            "invalid audio script should be rejected");
    require(diagnostic.code == expectedCode, "failure should have a stable diagnostic code");
    require(output.name.empty() && output.chain.empty() && output.workstationChain.empty(),
            "failed compilation must not leave a partial output program");
    require(!diagnostic.message.empty(), "failure should include a diagnostic message");
}


void testSpatialFieldVasPresetCompilesAndExecutesOffline() {
    const std::string source = R"vas(audio "Spatial Field / Position Mix Reference" {
        chain {
            plugin "relativity-pan" {
                amount = 0.46;
                tone = 0.62;
                rate = 0.32;
                mix = 0.80;
            }
            plugin "doppler-horizon" {
                amount = 0.24;
                tone = 0.58;
                rate = 0.18;
                mix = 0.35;
            }
            plugin "coherence-meter" {
            }
        }
    })vas";
    ventu::AudioScriptProgram program;
    ventu::AudioScriptDiagnostic diagnostic;
    require(ventu::compileAudioScript(source, program, diagnostic),
            "the spatial-field .vas example should compile");
    require(program.chain.size() == 3u,
            "the spatial-field .vas example should preserve all three steps");
    require(program.chain[0].pluginId == "relativity-pan",
            "the stereo-field processor should remain first");
    require(program.chain[1].pluginId == "doppler-horizon",
            "the offline motion-colour processor should remain second");
    require(program.chain[2].pluginId == "coherence-meter",
            "the analyzer should remain last");

    auto audio = fixture();
    const auto report = ventu::executeAudioScript(program, audio);
    require(report.success && report.completedSteps == 3u,
            "the spatial-field .vas chain should execute transactionally offline");
}


void testHeavyweightEastCoastPresetCompilesAndRendersDeterministically() {
    std::ifstream preset("examples/audio-scripts/heavyweight-east-coast.vas",
                         std::ios::binary);
    require(preset.good(), "the heavyweight East Coast .vas preset should be available");
    const std::string source((std::istreambuf_iterator<char>(preset)),
                             std::istreambuf_iterator<char>());

    ventu::AudioScriptProgram program;
    ventu::AudioScriptDiagnostic diagnostic;
    require(ventu::compileAudioScript(source, program, diagnostic),
            "the heavyweight East Coast .vas preset should compile");
    require(program.chain.size() == 8u,
            "the preset should contain seven processors and a final coherence meter");
    require(program.chain[0].pluginId == "quark-confiner" &&
            program.chain[1].pluginId == "color-charge-eq" &&
            program.chain[2].pluginId == "top-quark-mass" &&
            program.chain[3].pluginId == "strange-quark" &&
            program.chain[4].pluginId == "pion-punch" &&
            program.chain[5].pluginId == "gluon-glue" &&
            program.chain[6].pluginId == "charm-exciter" &&
            program.chain[7].pluginId == "coherence-meter",
            "the preset must preserve its reviewed low-to-high processing order");

    auto first = fixture();
    auto replay = first;
    const std::size_t originalSamples = first.samples.size();
    const auto firstReport = ventu::executeAudioScript(program, first);
    const auto replayReport = ventu::executeAudioScript(program, replay);
    require(firstReport.success && firstReport.completedSteps == 8u,
            "the full preset should execute through the offline Quantum chain");
    require(replayReport.success && replay.samples == first.samples,
            "identical source audio and preset must produce an identical replay");
    require(first.samples.size() == originalSamples,
            "the preset must preserve the original audio buffer shape");
    for (float sample : first.samples) {
        require(std::isfinite(sample), "the preset must not emit non-finite samples");
    }
}

void testInvalidPrograms() {
    expectCompileFailure(
        R"vas(audio "bad" { chain { plugin "not-installed" {} } })vas",
        "VAS-SEM-0004");
    expectCompileFailure(
        R"vas(audio "bad" { chain { plugin "strange-quark" { amount = 0.5; amount = 0.6; } } })vas",
        "VAS-SEM-0006");
    expectCompileFailure(
        R"vas(audio "bad" { chain { plugin "strange-quark" { wet = 0.5; } } })vas",
        "VAS-SEM-0005");
    expectCompileFailure(
        R"vas(audio "bad" { chain { plugin "strange-quark" { amount = 1.01; } } })vas",
        "VAS-SEM-0007");
    expectCompileFailure(
        R"vas(audio "bad" { chain { plugin "strange-quark" { amount = 0.5 } } })vas",
        "VAS-PARSE-0001");
    expectCompileFailure(
        R"vas(audio "empty" { chain { } })vas",
        "VAS-SEM-0003");
}

void testSourceBoundsAndEncoding() {
    expectCompileFailure(std::string(ventu::kAudioScriptMaxSourceBytes + 1u, ' '),
                         "VAS-LEX-0007");

    std::string tokenSoup;
    for (std::size_t index = 0u; index < 5000u; ++index) {
        tokenSoup += "name ";
    }
    expectCompileFailure(tokenSoup, "VAS-LEX-0002");

    std::string embeddedNul = validScript();
    embeddedNul.push_back('\0');
    expectCompileFailure(embeddedNul, "VAS-LEX-0008");

    std::string invalidUtf8 = "audio ";
    invalidUtf8.push_back(static_cast<char>(0xC0));
    invalidUtf8 += " { }";
    expectCompileFailure(invalidUtf8, "VAS-LEX-0009");
}

void testStepLimit() {
    std::string source = "audio \"limit\" { chain {";
    for (std::size_t index = 0u; index < ventu::kAudioScriptMaxSteps + 1u; ++index) {
        source += " plugin \"strange-quark\" {}";
    }
    source += " } }";
    expectCompileFailure(source, "VAS-SEM-0002");
}

void testMalformedStringAndTrailingInput() {
    expectCompileFailure(
        R"vas(audio "bad
" { chain { plugin "strange-quark" {} } })vas",
        "VAS-LEX-0003");
    expectCompileFailure(
        R"vas(audio "bad" { chain { plugin "strange-quark" {} } } extra)vas",
        "VAS-PARSE-0001");
}

void testInvalidExecutionPlanFailsClosed() {
    auto audio = fixture();
    ventu::AudioScriptProgram empty;
    const auto report = ventu::executeAudioScript(empty, audio);
    require(!report.success, "an empty or hand-built invalid plan should not execute");
    require(!report.message.empty(), "invalid execution should explain the rejection");
}


void testMixedEngineUnifiedScript() {
    const std::string source = R"vas(audio "Unified Rack" {
    chain {
        plugin "quantum:strange-quark" {
            amount = 0.62;
            tone = 0.78;
            rate = 0.24;
            mix = 0.71;
        }
        plugin "suite:tape-saturator-pro" {
            amount = 0.68;
            wet = 0.55;
            rate = 0.31;
            tone = 0.62;
            width = 0.50;
        }
        plugin "humanizer:microswing" {
            p1 = 15;
            p2 = 20;
            p3 = 10;
            p4 = 5;
            p5 = -0.5;
        }
    }
}
)vas";
    ventu::AudioScriptProgram program;
    ventu::AudioScriptDiagnostic diagnostic;
    require(ventu::compileAudioScript(source, program, diagnostic),
            "namespaced Quantum, Suite and Humanizer blocks should compile");
    require(program.workstationChain.size() == 3u,
            "unified plan should retain all three engine types");
    require(program.chain.size() == 1u,
            "legacy Quantum compatibility view should retain only Quantum steps");
    require(program.workstationChain[0].engine == ventu::AudioWorkstationEngine::Quantum,
            "first step should target Quantum");
    require(program.workstationChain[1].engine == ventu::AudioWorkstationEngine::AudioSuite,
            "second step should target Audio Suite");
    require(program.workstationChain[2].engine == ventu::AudioWorkstationEngine::LiveHumanizer,
            "third step should target Live Humanizer");
    require(std::abs(program.workstationChain[2].parameters[4] + 0.5) < 1e-12,
            "signed P5 values should survive parsing");

    auto legacyAudio = fixture();
    const auto legacyBefore = legacyAudio.samples;
    const auto legacyReport = ventu::executeAudioScript(program, legacyAudio);
    require(!legacyReport.success,
            "Quantum-only compatibility execution must reject mixed-engine plans");
    require(legacyAudio.samples == legacyBefore,
            "rejected legacy execution must not partially run the Quantum subset");

    auto audio = fixture();
    const auto report = ventu::executeUnifiedAudioScript(program, audio);
    require(report.success && report.completedSteps == 3u,
            "unified script should render the cross-engine chain");
}

void testSuiteAndHumanizerScriptParameterRanges() {
    const std::string invalid = R"vas(audio "Invalid P5" {
    chain {
        plugin "humanizer:microswing" { p5 = -1.5; }
    }
}
)vas";
    ventu::AudioScriptProgram program;
    ventu::AudioScriptDiagnostic diagnostic;
    require(!ventu::compileAudioScript(invalid, program, diagnostic),
            "out-of-range signed Humanizer control should be rejected");
    require(diagnostic.code == "VAS-SEM-0007",
            "native parameter range failure should have a stable diagnostic");
}


void testQualityConsciousRackFileUsesUnifiedOfflinePipeline() {
    const auto scriptPath = std::filesystem::path(VENTU_SOURCE_DIR) /
        "examples" / "audio-scripts" / "quality-conscious-heavyweight.vas";
    std::ifstream scriptFile(scriptPath, std::ios::binary);
    require(scriptFile.good(), "quality-conscious .vas example should be readable");
    const std::string script((std::istreambuf_iterator<char>(scriptFile)),
                             std::istreambuf_iterator<char>());

    ventu::AudioScriptProgram program;
    ventu::AudioScriptDiagnostic diagnostic;
    require(ventu::compileAudioScript(script, program, diagnostic),
            "quality-conscious .vas rack should compile");
    require(program.workstationChain.size() == 3u,
            "rack should retain all three explicitly namespaced stages");
    require(program.workstationChain[0].engine == ventu::AudioWorkstationEngine::Quantum,
            "first rack stage should resolve to Quantum");
    require(program.workstationChain[1].engine == ventu::AudioWorkstationEngine::AudioSuite,
            "second rack stage should resolve to Audio Suite");
    require(program.workstationChain[2].engine == ventu::AudioWorkstationEngine::Quantum,
            "final coherence stage should resolve to Quantum");

    auto audio = fixture();
    const auto originalFrames = audio.frames();
    const auto originalSamples = audio.samples;

    ventu::AudioWorkstationOptions options;
    options.enableLivingEnhancer = true;
    options.living.enabled = true;
    options.living.seed = 0x51A7E123u;
    options.living.warmth = 0.18F;
    options.living.transientPunch = 0.15F;
    options.living.stereoWidth = 0.06F;
    options.living.deHarsh = 0.14F;
    options.living.noiseAmount = 0.0F;
    options.living.outputCeiling = 0.95F;
    options.enableMastering = true;
    options.mastering.enabled = true;
    options.mastering.removeDc = true;
    options.mastering.highPassHz = 25;
    options.mastering.inputGainDb = 0.0;
    options.mastering.ceilingDbtp = -1.0;
    options.mastering.lookaheadMs = 5.0;
    options.mastering.releaseMs = 80.0;
    options.mastering.oversampling = 4u;

    const auto report = ventu::executeUnifiedAudioScript(program, audio, options);
    require(report.success && report.completedSteps == 3u,
            "rack modules should run before the optional enhancer and mastering stages");
    require(report.living.valid && report.living.processed,
            "Living Audio Enhancer should contribute a verified processing report");
    require(report.mastering.valid && report.mastering.processed,
            "linked-channel mastering should contribute a verified processing report");
    require(audio.frames() == originalFrames,
            "the unified offline pipeline must preserve the original frame count");
    require(audio.samples != originalSamples,
            "the enabled rack and finishing stages should produce an audible sample change");
}

} // namespace

int main() {
    testCompileAndDefaultParameters();
    testOfflineTransactionalExecution();
    testSpatialFieldVasPresetCompilesAndExecutesOffline();
    testHeavyweightEastCoastPresetCompilesAndRendersDeterministically();
    testInvalidPrograms();
    testSourceBoundsAndEncoding();
    testStepLimit();
    testMalformedStringAndTrailingInput();
    testInvalidExecutionPlanFailsClosed();
    testMixedEngineUnifiedScript();
    testSuiteAndHumanizerScriptParameterRanges();
    testQualityConsciousRackFileUsesUnifiedOfflinePipeline();
    std::cout << "Ventu Audio Script v1 tests passed\n";
    return 0;
}
