#include "generation_advisor.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <initializer_list>
#include <string>
#include <string_view>
#include <utility>

namespace ventu {
namespace {

std::string fold(std::string_view input) {
    std::string result;
    result.reserve(input.size());
    for (const unsigned char ch : input) {
        result.push_back(static_cast<char>(std::tolower(ch)));
    }
    return result;
}

bool containsAny(std::string_view text,
                 std::initializer_list<std::string_view> terms) noexcept {
    for (const auto term : terms) {
        if (text.find(term) != std::string_view::npos) return true;
    }
    return false;
}

int requestedTempo(std::string_view text) noexcept {
    for (std::size_t pos = 0u; pos < text.size();) {
        if (!std::isdigit(static_cast<unsigned char>(text[pos]))) {
            ++pos;
            continue;
        }

        const std::size_t begin = pos;
        while (pos < text.size()
               && std::isdigit(static_cast<unsigned char>(text[pos]))) {
            ++pos;
        }

        int value = 0;
        const auto token = text.substr(begin, pos - begin);
        if (token.size() > 3u) continue;
        for (const char digit : token) value = value * 10 + (digit - '0');
        if (value < 40 || value > 240) continue;

        std::size_t after = pos;
        while (after < text.size()
               && std::isspace(static_cast<unsigned char>(text[after]))) {
            ++after;
        }
        const bool markerAfter = text.substr(after, 3u) == "bpm";
        std::size_t before = begin;
        while (before > 0u
               && std::isspace(static_cast<unsigned char>(text[before - 1u]))) {
            --before;
        }
        const bool markerBefore = before >= 3u
            && text.substr(before - 3u, 3u) == "bpm";
        if (markerAfter || markerBefore) return value;
    }
    return 0;
}

struct Mutation final {
    int saturation;
    int grit;
    int density;
    int stereo;
    int highPass;
    int lowPass;
    double compression;
};

constexpr std::array<Mutation, 7u> kMutations{{
    {6, 4, 0, 0, 0, 0, 0.15},
    {4, 0, 5, 0, 0, 0, -0.35},
    {-4, -4, 0, -12, 0, 0, 0.0},
    {0, 0, 0, 8, 0, 0, 0.0},
    {2, 0, -2, -3, -4, 0, 0.0},
    {-4, -5, 0, -3, 5, -900, -0.2},
    {-7, -7, -3, -4, 0, 0, -0.55}
}};

Parameters mutate(const Parameters& source, const Mutation& mutation) {
    Parameters candidate = source;
    candidate.saturationPercent = std::clamp(
        source.saturationPercent + mutation.saturation, 0, 100);
    candidate.gritPercent = std::clamp(source.gritPercent + mutation.grit, 0, 100);
    candidate.densityPercent = std::clamp(source.densityPercent + mutation.density, 1, 100);
    candidate.stereoPercent = std::clamp(source.stereoPercent + mutation.stereo, 0, 100);

    const int nyquistGuard = std::max(121, source.sampleRate / 2 - 1);
    candidate.highPassHz = std::clamp(
        source.highPassHz + mutation.highPass, 20, nyquistGuard - 100);
    candidate.lowPassHz = std::clamp(
        source.lowPassHz + mutation.lowPass,
        candidate.highPassHz + 100, nyquistGuard);
    candidate.busCompressionRatio = std::clamp(
        source.busCompressionRatio + mutation.compression, 1.0, 12.0);
    return candidate;
}

double clampScore(double value) noexcept {
    return std::clamp(value, 0.0, 100.0);
}

double objectiveScore(const SampleQualityReport& report,
                      const Parameters& parameters) noexcept {
    double spectralScore = 68.0;
    if (report.spectrum.valid) {
        const double lowEnergy = report.spectrum.bandEnergyRatio[0]
                               + report.spectrum.bandEnergyRatio[1];
        const double airEnergy = report.spectrum.bandEnergyRatio[3]
                               + report.spectrum.bandEnergyRatio[4];

        double targetLow = 0.34;
        double targetAir = 0.18;
        switch (parameters.target) {
        case Target::Bass:
            targetLow = 0.78;
            targetAir = 0.045;
            break;
        case Target::Drums:
            targetLow = 0.40;
            targetAir = 0.20;
            break;
        case Target::Melody:
            targetLow = 0.18;
            targetAir = 0.25;
            break;
        case Target::OneShotKit:
            targetLow = 0.36;
            targetAir = 0.17;
            break;
        case Target::FullLoop:
            break;
        }

        const double lowScore = 100.0 - std::abs(lowEnergy - targetLow) * 170.0;
        const double airScore = 100.0 - std::abs(airEnergy - targetAir) * 260.0;
        spectralScore = clampScore(lowScore * 0.65 + airScore * 0.35);
    }

    double targetCrest = 9.0;
    switch (parameters.target) {
    case Target::Bass: targetCrest = 6.5; break;
    case Target::Drums: targetCrest = 9.5; break;
    case Target::Melody: targetCrest = 10.5; break;
    case Target::OneShotKit: targetCrest = 8.5; break;
    case Target::FullLoop: break;
    }
    const double dynamicsScore = clampScore(
        100.0 - std::abs(report.crestDb - targetCrest) * 5.5);
    const double monoScore = report.monoFoldDownAvailable
        ? clampScore(report.monoFoldDownRmsRatio * 100.0)
        : 100.0;

    const double technical = static_cast<double>(report.technicalScore);
    return clampScore(technical * 0.68 + spectralScore * 0.14
                      + dynamicsScore * 0.10 + monoScore * 0.08);
}

std::uint32_t scoreAsInteger(double score) noexcept {
    return static_cast<std::uint32_t>(std::lround(clampScore(score)));
}

std::vector<std::string> describeChanges(const Parameters& before,
                                         const Parameters& after) {
    std::vector<std::string> changes;
    const auto addInt = [&changes](const char* label, int oldValue, int newValue) {
        if (oldValue != newValue) {
            changes.emplace_back(std::string(label) + ": "
                + std::to_string(oldValue) + " -> " + std::to_string(newValue));
        }
    };
    addInt("Saturation", before.saturationPercent, after.saturationPercent);
    addInt("Grit", before.gritPercent, after.gritPercent);
    addInt("Density", before.densityPercent, after.densityPercent);
    addInt("Stereo width", before.stereoPercent, after.stereoPercent);
    addInt("High-pass", before.highPassHz, after.highPassHz);
    addInt("Low-pass", before.lowPassHz, after.lowPassHz);
    if (std::abs(before.busCompressionRatio - after.busCompressionRatio) > 1.0e-9) {
        changes.emplace_back("Bus compression ratio: "
            + std::to_string(before.busCompressionRatio) + " -> "
            + std::to_string(after.busCompressionRatio));
    }
    return changes;
}

} // namespace

GenerationAdvice adviseGeneration(std::string_view creativeBrief,
                                  const Parameters& current) {
    GenerationAdvice advice;
    advice.parameters = current;
    if (creativeBrief.empty() || creativeBrief.size() > 2048u) {
        advice.summary = "Creative brief must contain 1 to 2048 UTF-8 bytes.";
        return advice;
    }

    const std::string text = fold(creativeBrief);
    const std::string originalValidation = validate(current);
    if (!originalValidation.empty()) {
        advice.summary = "Current generator settings are invalid: " + originalValidation;
        return advice;
    }

    const auto match = [&advice](std::string term, std::string reason) {
        advice.matchedTerms.push_back(std::move(term));
        advice.recommendations.push_back(std::move(reason));
    };

    if (containsAny(text, {"dipset", "harlem", "diplomat", "cam'ron", "camron",
                           "neo-dipset"})) {
        advice.parameters.style = Style::HarlemDipTrap;
        advice.parameters.sampler = Sampler::MPC3000XL;
        match("Harlem / Dipset", "Harlem-style syncopation with a sampler-led East Coast pocket.");
    } else if (containsAny(text, {"east coast", "philly", "new york"})) {
        advice.parameters.style = Style::EastCoast;
        match("East Coast", "East Coast kick/snare placement and a sample-forward groove.");
    } else if (containsAny(text, {"boom bap", "boom-bap"})) {
        advice.parameters.style = Style::BoomBap;
        match("Boom Bap", "Boom-bap drum geometry and a grounded head-nod pulse.");
    } else if (containsAny(text, {"g-unit", "g unit", "50 cent"})) {
        advice.parameters.style = Style::GUnit;
        match("G-Unit", "A tighter, leaner East Coast drum profile.");
    } else if (containsAny(text, {"uk drill", "drill"})) {
        advice.parameters.style = Style::UKDrill;
        match("UK Drill", "A half-time drill pocket with controlled syncopation.");
    } else if (containsAny(text, {"uk grime", "grime"})) {
        advice.parameters.style = Style::UKGrime;
        match("UK Grime", "A sharper, more angular grime rhythmic profile.");
    } else if (containsAny(text, {"memphis"})) {
        advice.parameters.style = Style::Memphis;
        match("Memphis", "A Memphis-oriented rhythmic profile.");
    } else if (containsAny(text, {"atlanta"})) {
        advice.parameters.style = Style::AtlantaTrap;
        match("Atlanta", "A trap-first rhythmic profile with a more active hat grid.");
    } else if (containsAny(text, {"jazz rap", "jazz"})) {
        advice.parameters.style = Style::JazzRap;
        match("Jazz", "A looser jazz-rap pulse with room for harmonic movement.");
    } else if (containsAny(text, {"g-funk", "g funk"})) {
        advice.parameters.style = Style::Gfunk;
        match("G-Funk", "A smoother funk-oriented groove profile.");
    } else if (containsAny(text, {"trap", "808"})) {
        advice.parameters.style = Style::ModernTrap;
        match("Trap", "A modern trap rhythmic profile.");
    }

    const int tempo = requestedTempo(text);
    if (tempo != 0) {
        advice.parameters.bpm = tempo;
        match(std::to_string(tempo) + " BPM", "Use the tempo explicitly named in the brief.");
    }

    if (containsAny(text, {"one shot", "oneshot", "drum kit", "kit"})) {
        advice.parameters.target = Target::OneShotKit;
        match("One-shot kit", "Generate a one-shot kit rather than a full arrangement.");
    } else if (containsAny(text, {"drums", "percussion"})) {
        advice.parameters.target = Target::Drums;
        match("Drums", "Focus the render on the drum layer.");
    } else if (containsAny(text, {"808", "sub bass", "bassline", "bass"})) {
        advice.parameters.target = Target::Bass;
        match("Bass", "Focus the render on the low-frequency part.");
    } else if (containsAny(text, {"melody", "lead", "piano", "keys"})) {
        advice.parameters.target = Target::Melody;
        match("Melody", "Focus the render on the melodic part.");
    }

    if (containsAny(text, {"bell", "mallet"})) {
        advice.parameters.timbre = Timbre::Bell;
        match("Bell timbre", "Use a bell-like pitched source.");
    } else if (containsAny(text, {"pluck", "plucked"})) {
        advice.parameters.timbre = Timbre::Pluck;
        match("Pluck timbre", "Use a short plucked articulation.");
    } else if (containsAny(text, {"organ"})) {
        advice.parameters.timbre = Timbre::Organ;
        match("Organ timbre", "Use a sustained organ-like source.");
    } else if (containsAny(text, {"brass", "horn"})) {
        advice.parameters.timbre = Timbre::Brass;
        match("Brass timbre", "Use a brass-oriented melodic source.");
    } else if (containsAny(text, {"strings", "string section"})) {
        advice.parameters.timbre = Timbre::Strings;
        match("Strings timbre", "Use a layered string source.");
    } else if (containsAny(text, {"piano", "keys"})) {
        advice.parameters.timbre = Timbre::Keys;
        match("Keys timbre", "Keep the melodic source in the keys family.");
    }

    if (containsAny(text, {"fat", "heavy", "weight", "thick", "grit"})) {
        advice.parameters.saturationPercent = std::clamp(
            advice.parameters.saturationPercent + 8, 0, 100);
        advice.parameters.gritPercent = std::clamp(
            advice.parameters.gritPercent + 6, 0, 100);
        match("Weight", "Add a measured saturation/grit lift; keep the master ceiling independent.");
    }
    if (containsAny(text, {"wide", "stereo", "spacious"})) {
        advice.parameters.stereoPercent = std::clamp(
            advice.parameters.stereoPercent + 8, 0, 100);
        match("Stereo width", "Increase width moderately and verify the mono fold-down.");
    }
    if (containsAny(text, {"mono", "centered", "centre"})) {
        advice.parameters.stereoPercent = std::min(advice.parameters.stereoPercent, 30);
        match("Mono compatibility", "Keep the image closer to the centre.");
    }
    if (containsAny(text, {"warm", "vinyl", "dust", "analog", "analogue"})) {
        advice.parameters.vinylDust = advice.parameters.vinylDust
            || containsAny(text, {"vinyl", "dust"});
        advice.parameters.sampler = Sampler::MPC3000XL;
        advice.parameters.livingEnhancementEnabled = true;
        advice.parameters.livingWarmthPercent = std::max(
            advice.parameters.livingWarmthPercent, 48);
        match("Warmth", "Enable the existing living-enhancement path with conservative warmth.");
    }
    if (containsAny(text, {"human", "live", "organic", "loose"})) {
        advice.parameters.microHumanize = true;
        match("Human feel", "Preserve controlled micro-humanization.");
    }
    if (containsAny(text, {"master", "release ready", "final export"})) {
        advice.parameters.masteringEnabled = true;
        match("Mastering", "Enable the existing offline true-peak mastering stage.");
    }
    if (containsAny(text, {"chipmunk", "pitched sample", "soul chop"})) {
        advice.parameters.sampler = Sampler::MPC3000XL;
        advice.parameters.sourceChopSteps = 8;
        if (advice.parameters.sourceSamplePath.empty()) {
            advice.recommendations.emplace_back(
                "Load a licensed source sample to use pitched chops; no sample is invented or fetched.");
        } else {
            advice.parameters.sourcePitchSemitones = std::clamp(
                advice.parameters.sourcePitchSemitones + 3, -12, 12);
        }
        match("Pitched sample workflow", "Select the MPC-style chop profile; source material stays user-supplied.");
    }

    if (advice.matchedTerms.empty()) {
        advice.summary = "No explicit production tags were recognised; the current settings were preserved.";
        advice.recommendations.emplace_back(
            "Add a style, BPM, musical role, timbre or mix intention to guide the local advisor.");
    } else {
        advice.summary = "Local creative rules produced a deterministic starting point. Review it before rendering.";
    }
    advice.valid = validate(advice.parameters).empty();
    if (!advice.valid) {
        advice.parameters = current;
        advice.summary = "The brief produced a parameter combination that failed validation; current settings were kept.";
    }
    return advice;
}

GenerationImprovementResult improveGeneration(
    const Parameters& base, const GenerationImprovementOptions& options,
    const AudioBuffer* sourceSample) {
    GenerationImprovementResult result;
    result.selectedParameters = base;

    if (options.candidateLimit == 0u || options.candidateLimit > 8u) {
        result.message = "Candidate limit must be between 1 and 8, including the untouched baseline.";
        return result;
    }
    if (!std::isfinite(options.minimumScoreGain)
        || options.minimumScoreGain < 0.0 || options.minimumScoreGain > 25.0) {
        result.message = "Minimum score gain must be finite and between 0 and 25.";
        return result;
    }
    const auto validation = validate(base);
    if (!validation.empty()) {
        result.message = "Generator settings are invalid: " + validation;
        return result;
    }

    AudioBuffer loadedSource;
    const AudioBuffer* effectiveSource = sourceSample;
    if (effectiveSource == nullptr && !base.sourceSamplePath.empty()
        && base.target != Target::OneShotKit) {
        std::string sourceError;
        loadedSource = loadWave(std::filesystem::u8path(base.sourceSamplePath), sourceError);
        if (loadedSource.samples.empty()) {
            result.message = "Could not load the selected source sample: " + sourceError;
            return result;
        }
        effectiveSource = &loadedSource;
    }
    if (effectiveSource != nullptr
        && (effectiveSource->channels != 2 || effectiveSource->sampleRate <= 0
            || effectiveSource->samples.empty()
            || effectiveSource->samples.size() % 2u != 0u
            || effectiveSource->frames() > 20'000'000u)) {
        result.message = "Source sample must be a bounded, non-empty stereo buffer.";
        return result;
    }

    SampleQualityOptions qualityOptions;
    qualityOptions.maxRounds = 654u;
    qualityOptions.stableRounds = 2u;

    const auto evaluate = [&](const Parameters& candidate,
                              SampleQualityReport& quality,
                              double& score) -> bool {
        if (!validate(candidate).empty()) return false;
        const std::string oneShot = candidate.target == Target::OneShotKit ? "kick" : "";
        const AudioBuffer audio = render(candidate, 0, oneShot, effectiveSource);
        if (audio.samples.empty()) return false;
        quality = analyzeSampleQuality(audio, options.qualityProfile, qualityOptions);
        if (!quality.valid || quality.frames == 0u) return false;
        score = objectiveScore(quality, candidate);
        return std::isfinite(score);
    };

    double bestPreciseScore = 0.0;
    if (!evaluate(base, result.baselineQuality, bestPreciseScore)) {
        result.message = "Baseline render or signal-quality analysis failed; no settings were changed.";
        return result;
    }
    result.valid = true;
    result.candidatesEvaluated = 1u;
    result.baselineScore = scoreAsInteger(bestPreciseScore);
    result.bestScore = result.baselineScore;
    result.bestQuality = result.baselineQuality;

    for (std::size_t index = 0u;
         index < kMutations.size() && result.candidatesEvaluated < options.candidateLimit;
         ++index) {
        const Parameters candidate = mutate(base, kMutations[index]);
        if (describeChanges(base, candidate).empty() || !validate(candidate).empty()) continue;

        SampleQualityReport candidateQuality;
        double candidateScore = 0.0;
        if (!evaluate(candidate, candidateQuality, candidateScore)) continue;
        ++result.candidatesEvaluated;

        if (candidateScore > bestPreciseScore + options.minimumScoreGain) {
            bestPreciseScore = candidateScore;
            result.bestScore = scoreAsInteger(candidateScore);
            result.selectedParameters = candidate;
            result.bestQuality = std::move(candidateQuality);
        }
    }

    result.improved = result.bestScore > result.baselineScore;
    if (result.improved) {
        result.changes = describeChanges(base, result.selectedParameters);
        result.message = "A bounded local search found a candidate with a higher technical/sonic-fit score. Review before export.";
    } else {
        result.selectedParameters = base;
        result.bestQuality = result.baselineQuality;
        result.bestScore = result.baselineScore;
        result.message = "The untouched baseline scored best; no parameter change was applied.";
    }
    return result;
}

} // namespace ventu
