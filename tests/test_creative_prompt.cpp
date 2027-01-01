#include "creative_prompt.hpp"

#include <cstdlib>
#include <iostream>
#include <string>

namespace {

void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << static_cast<char>(10);
        std::exit(EXIT_FAILURE);
    }
}

void testPromptContainsTheBrief() {
    ventu::CreativePromptRecipe recipe;
    ventu::Parameters parameters;
    parameters.style = ventu::Style::HarlemDipTrap;
    parameters.bpm = 93;
    parameters.rootNote = 5;
    parameters.bars = 16;

    ventu::CreativePromptDocument document;
    std::string error;
    require(ventu::buildCreativePrompt(recipe, parameters, document, error),
            "a valid brief should compose");
    require(document.positive.find("Harlem Dip-Trap") != std::string::npos,
            "the selected genre should appear in the positive prompt");
    require(document.positive.find("93 BPM") != std::string::npos,
            "the selected tempo should appear in the positive prompt");
    require(document.positive.find("key F") != std::string::npos,
            "the selected key should appear in the positive prompt");
    require(document.positive.find("16 bars") != std::string::npos,
            "the full arrangement length should appear in the positive prompt");
    require(document.negative.find("No vocals") != std::string::npos,
            "the negative prompt should contain production guardrails");
}

void testRecipeMapsIntoRendererParameters() {
    ventu::CreativePromptRecipe recipe;
    recipe.energyPercent = 100;
    recipe.swingAmountPercent = 100;
    recipe.gritPercent = 72;
    recipe.punchPercent = 100;
    recipe.sampleTexture = "Warm dusty vinyl soul chops";
    recipe.drumFeel = "Drill rolls with swung trap hats";
    recipe.bassCharacter = "Deep saturated mono sub and 808";

    ventu::Parameters parameters;
    std::string error;
    require(ventu::applyCreativePromptRecipe(recipe, parameters, error),
            "a valid recipe should map into the renderer");
    require(parameters.densityPercent == 90,
            "energy should map to the bounded density range");
    require(parameters.swingPercent == 66,
            "swing should map to the supported groove range");
    require(parameters.gritPercent == 72 && parameters.saturationPercent > 8,
            "grit should drive saturation");
    require(parameters.livingTransientPunchPercent == 100,
            "punch should drive transient enhancement");
    require(parameters.vinylDust && parameters.sampler == ventu::Sampler::MPC3000XL,
            "vinyl/soul texture should choose the dusty MPC sample path");
    require(parameters.tripletRolls,
            "trap/drill drum intent should enable roll-capable phrasing");
    require(parameters.highPassHz == 28,
            "sub/808 intent should retain a low bass high-pass cutoff");
}

void testInvalidRecipesFailClosed() {
    ventu::CreativePromptRecipe recipe;
    recipe.punchPercent = 101;
    ventu::Parameters parameters;
    const int originalDensity = parameters.densityPercent;
    std::string error;

    require(!ventu::applyCreativePromptRecipe(recipe, parameters, error),
            "out-of-range controls should be rejected");
    require(!error.empty(), "validation should provide a diagnostic");
    require(parameters.densityPercent == originalDensity,
            "failed validation should not partially mutate renderer parameters");

    recipe.punchPercent = 90;
    recipe.concept.clear();
    ventu::CreativePromptDocument document;
    require(!ventu::buildCreativePrompt(recipe, parameters, document, error),
            "an empty concept should be rejected");
}

} // namespace

int main() {
    testPromptContainsTheBrief();
    testRecipeMapsIntoRendererParameters();
    testInvalidRecipesFailClosed();
    std::cout << "Ventu creative prompt tests passed." << static_cast<char>(10);
    return EXIT_SUCCESS;
}
