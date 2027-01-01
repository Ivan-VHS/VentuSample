#include "beat_prompt.hpp"

#include <algorithm>
#include <cctype>
#include <initializer_list>
#include <regex>
#include <string>
#include <string_view>

namespace ventu {
namespace {

std::string lowerAscii(std::string_view value) {
    std::string result(value);
    std::transform(result.begin(), result.end(), result.begin(),
                   [](unsigned char character) {
                       return static_cast<char>(std::tolower(character));
                   });
    return result;
}

bool containsAny(const std::string& text,
                 std::initializer_list<std::string_view> terms) {
    return std::any_of(terms.begin(), terms.end(),
                       [&text](std::string_view term) {
                           return text.find(term) != std::string::npos;
                       });
}

int clampPercent(int value) {
    return std::clamp(value, 0, 100);
}

void applyStyle(BeatPromptResult& result, const std::string& text) {
    auto& p = result.parameters;
    if (containsAny(text, {"harlem dip", "dipset", "harlem", "харлем", "дипсет"})) {
        p.style = Style::HarlemDipTrap;
        p.bpm = 93;
        p.swingPercent = 60;
        p.densityPercent = 65;
        p.gritPercent = 38;
        p.saturationPercent = 35;
        p.stereoPercent = 58;
        p.sampler = Sampler::MPC3000XL;
        result.styleMatched = true;
    } else if (containsAny(text, {"g-unit", "g unit", "gunit"})) {
        p.style = Style::GUnit;
        p.bpm = 93;
        p.swingPercent = 55;
        p.densityPercent = 68;
        p.gritPercent = 24;
        p.saturationPercent = 32;
        p.stereoPercent = 64;
        result.styleMatched = true;
    } else if (containsAny(text, {"uk drill", "drill", "дрилл"})) {
        p.style = Style::UKDrill;
        p.bpm = 142;
        p.swingPercent = 52;
        p.densityPercent = 78;
        p.gritPercent = 18;
        p.saturationPercent = 28;
        p.stereoPercent = 62;
        result.styleMatched = true;
    } else if (containsAny(text, {"uk grime", "grime", "грайм"})) {
        p.style = Style::UKGrime;
        p.bpm = 140;
        p.swingPercent = 54;
        p.densityPercent = 82;
        p.gritPercent = 26;
        p.saturationPercent = 34;
        p.stereoPercent = 58;
        result.styleMatched = true;
    } else if (containsAny(text, {"memphis", "мемфис"})) {
        p.style = Style::Memphis;
        p.bpm = 140;
        p.swingPercent = 52;
        p.densityPercent = 66;
        p.gritPercent = 48;
        p.saturationPercent = 42;
        p.stereoPercent = 54;
        result.styleMatched = true;
    } else if (containsAny(text, {"atlanta trap", "atlanta", "атланта"})) {
        p.style = Style::AtlantaTrap;
        p.bpm = 142;
        p.swingPercent = 53;
        p.densityPercent = 76;
        p.gritPercent = 18;
        p.saturationPercent = 28;
        p.stereoPercent = 74;
        result.styleMatched = true;
    } else if (containsAny(text, {"modern trap", "trap", "трэп", "трап"})) {
        p.style = Style::ModernTrap;
        p.bpm = 140;
        p.swingPercent = 54;
        p.densityPercent = 74;
        p.gritPercent = 16;
        p.saturationPercent = 26;
        p.stereoPercent = 76;
        result.styleMatched = true;
    } else if (containsAny(text, {"g-funk", "g funk", "gfunk"})) {
        p.style = Style::Gfunk;
        p.bpm = 96;
        p.swingPercent = 56;
        p.densityPercent = 60;
        p.gritPercent = 20;
        p.saturationPercent = 30;
        p.stereoPercent = 82;
        result.styleMatched = true;
    } else if (containsAny(text, {"jazz rap", "jazz", "джаз"})) {
        p.style = Style::JazzRap;
        p.bpm = 88;
        p.swingPercent = 64;
        p.densityPercent = 52;
        p.gritPercent = 18;
        p.saturationPercent = 20;
        p.stereoPercent = 72;
        result.styleMatched = true;
    } else if (containsAny(text, {"boom trap", "boom-trap"})) {
        p.style = Style::BoomTrap;
        p.bpm = 120;
        p.swingPercent = 56;
        p.densityPercent = 72;
        p.gritPercent = 26;
        p.saturationPercent = 34;
        p.stereoPercent = 70;
        result.styleMatched = true;
    } else if (containsAny(text, {"east coast", "east-coast", "eastcoast", "восточное побережье"})) {
        p.style = Style::EastCoast;
        p.bpm = 93;
        p.swingPercent = 59;
        p.densityPercent = 64;
        p.gritPercent = 24;
        p.saturationPercent = 28;
        p.stereoPercent = 66;
        p.sampler = Sampler::MPC3000XL;
        result.styleMatched = true;
    } else if (containsAny(text, {"boom bap", "boom-bap", "бум бэп", "бум-бэп"})) {
        p.style = Style::BoomBap;
        p.bpm = 88;
        p.swingPercent = 63;
        p.densityPercent = 60;
        p.gritPercent = 38;
        p.saturationPercent = 32;
        p.stereoPercent = 54;
        p.sampler = Sampler::MPC2500;
        result.styleMatched = true;
    } else if (containsAny(text, {"cripple trill"})) {
        p.style = Style::CrippleTrill;
        p.bpm = 150;
        p.swingPercent = 53;
        p.densityPercent = 82;
        result.styleMatched = true;
    } else if (containsAny(text, {"golden era", "golden-era"})) {
        p.style = Style::BillionaireGoldenEra;
        p.bpm = 90;
        p.swingPercent = 62;
        p.densityPercent = 58;
        p.gritPercent = 32;
        p.saturationPercent = 28;
        result.styleMatched = true;
    }

    if (result.styleMatched) result.matchedCues.emplace_back("style profile");
}

void applyExplicitControls(BeatPromptResult& result, const std::string& text) {
    auto& p = result.parameters;

    static const std::regex bpmPattern(
        R"((?:bpm|tempo|темп)\s*[:=]?\s*(\d{2,3})|(\d{2,3})\s*(?:bpm|уд\s*\/\s*мин))",
        std::regex_constants::icase);
    std::smatch tempo;
    if (std::regex_search(text, tempo, bpmPattern)) {
        const std::string value = tempo[1].matched ? tempo[1].str() : tempo[2].str();
        const int bpm = std::stoi(value);
        if (bpm >= 60 && bpm <= 190) {
            p.bpm = bpm;
            result.tempoMatched = true;
            result.matchedCues.emplace_back("explicit tempo");
        }
    }

    static const std::regex barsPattern(
        R"((\d{1,2})\s*(?:bars?|тактов?))",
        std::regex_constants::icase);
    std::smatch bars;
    if (std::regex_search(text, bars, barsPattern)) {
        const int count = std::stoi(bars[1].str());
        if (count >= 1 && count <= 16) {
            p.bars = count;
            result.matchedCues.emplace_back("bar count");
        }
    }

    if (containsAny(text, {"sparse", "minimal", "space", "редкий", "минимал"}))
        p.densityPercent -= 18;
    if (containsAny(text, {"busy", "rolling", "dense", "layered", "плотный", "насыщенный"}))
        p.densityPercent += 14;
    if (containsAny(text, {"swung", "shuffle", "loose pocket", "свинг", "свингующий"}))
        p.swingPercent += 4;
    if (containsAny(text, {"straight", "rigid", "quantized", "ровный грув"}))
        p.swingPercent = 50;
    if (containsAny(text, {"dusty", "vinyl", "tape", "crackle", "пыльный", "винил", "плёнка"})) {
        p.gritPercent = std::max(p.gritPercent, 52);
        p.vinylDust = true;
        result.matchedCues.emplace_back("vinyl / tape texture");
    }
    if (containsAny(text, {"clean", "pristine", "polished", "чистый", "чисто"})) {
        p.gritPercent -= 12;
        p.vinylDust = false;
    }
    if (containsAny(text, {"warm", "analog", "warmth", "тёплый", "аналоговый"}))
        p.saturationPercent += 12;
    if (containsAny(text, {"aggressive", "hard", "heavy", "knock", "жёсткий", "мощный"})) {
        p.saturationPercent += 10;
        p.densityPercent += 5;
    }
    if (containsAny(text, {"wide", "spacious", "широкий", "ширина"}))
        p.stereoPercent = std::max(p.stereoPercent, 82);
    if (containsAny(text, {"narrow", "mono", "узкий", "моно"}))
        p.stereoPercent = std::min(p.stereoPercent, 52);
    if (containsAny(text, {"triplet rolls", "triplet hats", "триольные роллы"}))
        p.tripletRolls = true;
    if (containsAny(text, {"no triplets", "straight hats", "без триолей"}))
        p.tripletRolls = false;
    if (containsAny(text, {"drums only", "drum loop", "только ударные"}))
        p.target = Target::Drums;
    else if (containsAny(text, {"bass only", "808 only", "только бас"}))
        p.target = Target::Bass;
    else if (containsAny(text, {"melody only", "lead only", "только мелодия"}))
        p.target = Target::Melody;

    if (containsAny(text, {"mpc 2500", "mpc2500"})) p.sampler = Sampler::MPC2500;
    else if (containsAny(text, {"mpc 5000", "mpc5000"})) p.sampler = Sampler::MPC5000;
    else if (containsAny(text, {"mpc 3000", "mpc3000"})) p.sampler = Sampler::MPC3000XL;

    if (containsAny(text, {"rhodes", "electric piano", "электропиано"}))
        p.timbre = Timbre::Keys;
    else if (containsAny(text, {"bell", "celesta", "колокол"}))
        p.timbre = Timbre::Bell;
    else if (containsAny(text, {"organ", "орган"}))
        p.timbre = Timbre::Organ;
    else if (containsAny(text, {"brass", "horn", "медь", "духовые"}))
        p.timbre = Timbre::Brass;
    else if (containsAny(text, {"strings", "violins", "струнные"}))
        p.timbre = Timbre::Strings;
    else if (containsAny(text, {"pluck", "plucked", "плектр"}))
        p.timbre = Timbre::Pluck;

    p.swingPercent = std::clamp(p.swingPercent, 50, 68);
    p.densityPercent = clampPercent(p.densityPercent);
    p.gritPercent = clampPercent(p.gritPercent);
    p.saturationPercent = clampPercent(p.saturationPercent);
    p.stereoPercent = clampPercent(p.stereoPercent);
}

} // namespace

BeatPromptResult conditionBeatPrompt(std::string_view prompt,
                                     const Parameters& startingPoint) {
    BeatPromptResult result;
    result.parameters = startingPoint;

    if (prompt.size() > 512u) {
        result.message = "Prompt exceeds the 512-byte safety limit.";
        return result;
    }

    const auto first = prompt.find_first_not_of(" \t\r\n");
    if (first == std::string_view::npos) {
        result.message = "Enter a prompt describing the beat.";
        return result;
    }
    const auto last = prompt.find_last_not_of(" \t\r\n");
    const std::string trimmed(prompt.substr(first, last - first + 1u));
    const std::string text = lowerAscii(trimmed);
    result.parameters.promptText = trimmed;

    applyStyle(result, text);
    applyExplicitControls(result, text);

    if (containsAny(text, {"minor", "минор"})) {
        result.parameters.scale = Scale::NaturalMinor;
        result.matchedCues.emplace_back("minor mood");
    } else if (containsAny(text, {"major", "мажор"})) {
        result.parameters.scale = Scale::Major;
        result.matchedCues.emplace_back("major mood");
    } else if (containsAny(text, {"dorian"})) {
        result.parameters.scale = Scale::Dorian;
    } else if (containsAny(text, {"phrygian"})) {
        result.parameters.scale = Scale::Phrygian;
    }

    result.valid = true;
    result.message = result.matchedCues.empty()
        ? "Prompt stored; existing manual parameters were preserved."
        : "Prompt mapped to the existing deterministic generator controls.";
    return result;
}

} // namespace ventu
