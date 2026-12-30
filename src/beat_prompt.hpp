#pragma once

#include "generator.hpp"

#include <string>
#include <string_view>
#include <vector>

namespace ventu {

struct BeatPromptResult {
    Parameters parameters;
    std::vector<std::string> matchedCues;
    bool styleMatched{false};
    bool tempoMatched{false};
    bool keyMatched{false};
    bool valid{false};
    std::string message;
};

// Deterministic, local prompt conditioning. It maps explicit words and values
// to the existing generator contract; it does not synthesize audio or call a model.
BeatPromptResult conditionBeatPrompt(std::string_view prompt,
                                     const Parameters& startingPoint);

} // namespace ventu
