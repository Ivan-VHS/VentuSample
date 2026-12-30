#include "beat_prompt.hpp"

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

void testPromptResolvesEastCoastControls() {
    ventu::Parameters base;
    const auto result = ventu::conditionBeatPrompt(
        "Dusty East Coast boom bap, 93 BPM, swung MPC 3000, warm Rhodes, 8 bars",
        base);

    require(result.valid, "a non-empty prompt should be accepted");
    require(result.styleMatched && result.parameters.style == ventu::Style::EastCoast,
            "East Coast wording should select the existing East Coast profile");
    require(result.tempoMatched && result.parameters.bpm == 93,
            "explicit BPM should be applied");
    require(result.parameters.bars == 8, "explicit bar count should be applied");
    require(result.parameters.swingPercent > 50, "swung wording should add pocket");
    require(result.parameters.vinylDust, "dusty wording should enable vinyl texture");
    require(result.parameters.timbre == ventu::Timbre::Keys,
            "Rhodes should use the existing keys timbre");
    require(result.parameters.promptText.find("East Coast") != std::string::npos,
            "the original prompt should be retained for the pack manifest");
}

void testPromptSupportsDifferentStyles() {
    ventu::Parameters base;
    const auto drill = ventu::conditionBeatPrompt("UK drill, 142 BPM, rolling hats", base);
    const auto jazz = ventu::conditionBeatPrompt("Jazz rap, laid-back, warm", base);
    const auto dipset = ventu::conditionBeatPrompt("Harlem Dipset soul chop", base);

    require(drill.valid && drill.parameters.style == ventu::Style::UKDrill,
            "UK drill prompt should map to the drill profile");
    require(drill.parameters.bpm == 142, "style default tempo should be applied");
    require(jazz.parameters.style == ventu::Style::JazzRap,
            "Jazz rap prompt should map to the jazz profile");
    require(dipset.parameters.style == ventu::Style::HarlemDipTrap,
            "Harlem/Dipset prompt should map to the Harlem profile");
}

void testManualSettingsSurviveUnmatchedPrompt() {
    ventu::Parameters base;
    base.bpm = 117;
    base.densityPercent = 42;
    base.seed = 123456;
    const auto result = ventu::conditionBeatPrompt("warm analog keys", base);

    require(result.valid, "generic prompt should remain usable");
    require(!result.styleMatched, "generic words should not invent a genre");
    require(result.parameters.bpm == 117, "manual tempo should be preserved");
    require(result.parameters.seed == 123456, "manual seed should be preserved");
    require(result.parameters.saturationPercent > base.saturationPercent,
            "explicit warm wording should shape the saturation starting point");
}

void testEmptyAndOversizedPromptsAreRejected() {
    ventu::Parameters base;
    require(!ventu::conditionBeatPrompt("   ", base).valid,
            "empty prompt should be rejected");
    require(!ventu::conditionBeatPrompt(std::string(513u, 'x'), base).valid,
            "oversized prompt should be rejected");
}

void testConditioningIsDeterministic() {
    ventu::Parameters base;
    const auto a = ventu::conditionBeatPrompt("G-Unit 93 BPM heavy drums", base);
    const auto b = ventu::conditionBeatPrompt("G-Unit 93 BPM heavy drums", base);
    require(a.parameters.style == b.parameters.style &&
            a.parameters.bpm == b.parameters.bpm &&
            a.parameters.swingPercent == b.parameters.swingPercent &&
            a.parameters.densityPercent == b.parameters.densityPercent &&
            a.parameters.gritPercent == b.parameters.gritPercent,
            "identical prompt and starting parameters must produce identical controls");
}

} // namespace

int main() {
    testPromptResolvesEastCoastControls();
    testPromptSupportsDifferentStyles();
    testManualSettingsSurviveUnmatchedPrompt();
    testEmptyAndOversizedPromptsAreRejected();
    testConditioningIsDeterministic();
    std::cout << "VENTUSAMPLE_BEAT_PROMPT:PASS\n";
    return 0;
}
