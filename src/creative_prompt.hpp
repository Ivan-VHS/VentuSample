#pragma once
#include "generator.hpp"
#include <string>
namespace ventu {
struct CreativePromptRecipe {
 std::string concept{"Nocturnal East Coast story with a cinematic edge"};
 std::string mood{"Nocturnal, confident, heavyweight"};
 std::string sampleTexture{"Pitched soul and gospel vinyl chops"};
 std::string drumFeel{"Swung East Coast boom-bap with modern trap hats"};
 std::string bassCharacter{"Saturated mono sub with tight 808 accents"};
 std::string arrangement{"DJ intro, verse pocket, wide hook, stripped bridge, decisive outro"};
 int energyPercent{78}, swingAmountPercent{58}, gritPercent{42}, punchPercent{84};
};
struct CreativePromptDocument { std::string positive, negative; };
bool buildCreativePrompt(const CreativePromptRecipe&, const Parameters&, CreativePromptDocument&, std::string&);
bool applyCreativePromptRecipe(const CreativePromptRecipe&, Parameters&, std::string&);
} // namespace ventu
