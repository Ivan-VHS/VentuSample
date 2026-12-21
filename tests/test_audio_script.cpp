#include "audio_script.hpp"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>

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
    require(output.name.empty() && output.chain.empty(),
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

} // namespace

int main() {
    testCompileAndDefaultParameters();
    testOfflineTransactionalExecution();
    testSpatialFieldVasPresetCompilesAndExecutesOffline();
    testInvalidPrograms();
    testSourceBoundsAndEncoding();
    testStepLimit();
    testMalformedStringAndTrailingInput();
    testInvalidExecutionPlanFailsClosed();
    std::cout << "Ventu Audio Script v1 tests passed\n";
    return 0;
}
