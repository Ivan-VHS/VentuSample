#include "creative_pack.hpp"

#include "audio_workstation.hpp"
#include "sample_quality.hpp"


#include <algorithm>
#include <array>
#include <cctype>
#include <fstream>
#include <iomanip>
#include <random>
#include <sstream>
#include <system_error>
#include <utility>

namespace ventu {
namespace {

std::string jsonEscape(const std::string& value) {
    std::ostringstream out;
    for (const unsigned char character : value) {
        switch (character) {
        case '"': out << "\\\""; break;
        case '\\': out << "\\\\"; break;
        case '\n': out << "\\n"; break;
        case '\r': out << "\\r"; break;
        case '\t': out << "\\t"; break;
        default:
            if (character < 0x20u) out << ' ';
            else out << static_cast<char>(character);
        }
    }
    return out.str();
}

std::string packSlug(const std::string& name) {
    std::string slug;
    slug.reserve(name.size());
    for (const unsigned char character : name) {
        if (std::isalnum(character)) {
            slug.push_back(static_cast<char>(std::tolower(character)));
        } else if (character == '-' || character == '_' || character == ' ') {
            if (slug.empty() || slug.back() != '_') slug.push_back('_');
        }
    }
    while (!slug.empty() && slug.back() == '_') slug.pop_back();
    return slug.empty() ? "ventu_pack" : slug;
}

const char* domainName(CineForgeDomain domain) {
    switch (domain) {
    case CineForgeDomain::Game: return "game";
    case CineForgeDomain::OperatingSystem: return "operating_system";
    case CineForgeDomain::Application: return "application";
    }
    return "game";
}

const char* modeName(CreativePackMode mode) {
    switch (mode) {
    case CreativePackMode::Parameters: return "parameters";
    case CreativePackMode::Random: return "random";
    case CreativePackMode::Reference: return "reference";
    }
    return "parameters";
}

std::uint32_t makeSeed(std::uint32_t requested) {
    if (requested != 0u) return requested;
    std::random_device source;
    const std::uint32_t value =
        (static_cast<std::uint32_t>(source()) << 16u) ^
        static_cast<std::uint32_t>(source());
    return value == 0u ? 0x6d2b79f5u : value;
}

int randomValue(std::mt19937& random, int minimum, int maximum) {
    return std::uniform_int_distribution<int>(minimum, maximum)(random);
}

void randomizeParameters(Parameters& parameters, std::uint32_t seed) {
    std::mt19937 random(seed);
    parameters.style = static_cast<Style>(randomValue(random, 0, 13));
    parameters.bpm = randomValue(random, 68, 174);
    parameters.rootNote = randomValue(random, 0, 11);
    parameters.scale = static_cast<Scale>(randomValue(random, 0, 5));
    parameters.sampler = static_cast<Sampler>(randomValue(random, 0, 3));
    parameters.timbre = static_cast<Timbre>(randomValue(random, 0, 5));
    parameters.bars = randomValue(random, 2, 8);
    parameters.swingPercent = randomValue(random, 50, 66);
    parameters.densityPercent = randomValue(random, 35, 88);
    parameters.gritPercent = randomValue(random, 8, 54);
    parameters.saturationPercent = randomValue(random, 12, 58);
    parameters.stereoPercent = randomValue(random, 48, 88);
    parameters.snareOffsetMs = randomValue(random, -10, 18);
    parameters.microHumanize = true;
    parameters.tripletRolls = randomValue(random, 0, 1) != 0;
    parameters.vinylDust = randomValue(random, 0, 1) != 0;
    parameters.masteringEnabled = true;
    parameters.masteringNormalizeIntegratedLoudness = true;
    parameters.masteringTargetIntegratedLufs = -14.0;
    parameters.masteringMaxLoudnessGainDb = 9.0;
    parameters.livingEnhancementEnabled = true;
}

bool makeDirectory(const std::filesystem::path& path, std::string& error) {
    std::error_code ec;
    if (!std::filesystem::create_directories(path, ec) && ec) {
        error = "Не удалось создать папку " + path.string() + ": " + ec.message();
        return false;
    }
    return true;
}

bool writeAudio(const std::filesystem::path& path, AudioBuffer& audio,
                const Parameters& parameters, int variation,
                std::size_t exportOrdinal, CreativePackQualitySummary& qualitySummary,
                std::vector<std::filesystem::path>& files, std::string& error) {
    if (audio.samples.empty()) {
        error = "Creative pack renderer returned an empty audio buffer.";
        return false;
    }

    std::vector<AudioWorkstationStep> chain;
    const auto appendStep = [&](std::string_view key, const std::array<double, 5>& values) {
        auto step = makeAudioWorkstationStep(key);
        if (step.moduleId.empty()) return false;
        step.parameters = values;
        chain.push_back(std::move(step));
        return true;
    };
    // Light, complementary colour stages from the unified 332-module rack:
    // tape-bias warmth, upper-mid de-harshing, then phase-coherent sub control.
    if (!appendStep("humanizer:tapebiassculpt", {14.0, 18.0, 22.0, 3.0, -0.35}) ||
        !appendStep("suite:de-harsh-pro", {0.13, 0.12, 0.25, 0.55, 0.50}) ||
        !appendStep("quantum:laser-coherence", {0.12, 0.24, 0.16, 0.18, 0.0}) ||
        !appendStep("suite:low-end-lock", {0.14, 0.12, 0.25, 0.55, 0.50})) {
        error = "Creative pack could not resolve a required module from the unified audio workstation.";
        return false;
    }

    AudioWorkstationOptions workstation;
    workstation.enableStochasticRouter = parameters.stochasticEnabled;
    workstation.stochastic.seed = deriveSeed(
        static_cast<std::uint32_t>(parameters.seed), variation, SeedDomain::Modulation);
    workstation.stochastic.mode = parameters.target == Target::OneShotKit
        ? MutationMode::ChaosOneShot : MutationMode::MicroVariation;
    workstation.stochastic.minPlugins = 2u;
    workstation.stochastic.maxPlugins = 3u;
    workstation.stochastic.parallelBranches = parameters.stochasticTopology == 0
        ? 0u : (parameters.stochasticTopology == 1 ? 3u : 2u);
    workstation.stochastic.wetMinimum = 0.10F;
    workstation.stochastic.wetMaximum = static_cast<float>(
        0.25 + 0.30 * static_cast<double>(parameters.stochasticIntensityPercent) / 100.0);
    workstation.stochastic.parameterDrift = static_cast<float>(
        0.03 + 0.10 * static_cast<double>(parameters.stochasticIntensityPercent) / 100.0);
    workstation.stochastic.outputCeilingDb = -1.0F;
    workstation.stochastic.maximumGainCompensationDb = 3.0F;
    workstation.stochastic.automaticGain = true;
    workstation.stochastic.removeDc = false; // final mastering owns DC removal.

    // The legacy 8-bit stochastic mask selects compatible processors from the
    // wider 66-plugin Audio Suite pool. An all-ones mask keeps the full pool.
    if (parameters.stochasticPluginMask != 0xFFu) {
        static const std::array<const char*, 8> compatiblePool{
            "filter-cascade", "eq-morpher", "tape-saturator-pro", "crush-analog",
            "hourglass-delay", "aetherfold", "morph-chimera", "mid-side-architect"
        };
        for (std::size_t bit = 0u; bit < compatiblePool.size(); ++bit) {
            if ((parameters.stochasticPluginMask & (1u << bit)) != 0u)
                workstation.stochastic.pluginPool.emplace_back(compatiblePool[bit]);
        }
        if (workstation.stochastic.pluginPool.empty()) {
            error = "Stochastic Router is enabled but its plugin mask selects no compatible processors.";
            return false;
        }
    }

    workstation.enableLivingEnhancer = parameters.livingEnhancementEnabled;
    workstation.living.enabled = parameters.livingEnhancementEnabled;
    workstation.living.warmth = static_cast<float>(parameters.livingWarmthPercent) / 100.0F;
    workstation.living.transientPunch =
        static_cast<float>(parameters.livingTransientPunchPercent) / 100.0F;
    workstation.living.stereoWidth =
        static_cast<float>(parameters.livingStereoWidthPercent) / 100.0F;
    workstation.living.deHarsh = static_cast<float>(parameters.livingDeHarshPercent) / 100.0F;
    workstation.living.seed = deriveSeed(
        static_cast<std::uint32_t>(parameters.seed), variation, SeedDomain::AudioEnhancement);

    workstation.enableMastering = parameters.masteringEnabled;
    workstation.mastering.enabled = parameters.masteringEnabled;
    workstation.mastering.normalizeIntegratedLoudness =
        parameters.masteringNormalizeIntegratedLoudness &&
        parameters.target == Target::FullLoop;
    workstation.mastering.targetIntegratedLufs = parameters.masteringTargetIntegratedLufs;
    workstation.mastering.maxLoudnessGainDb = parameters.masteringMaxLoudnessGainDb;
    workstation.mastering.ceilingDbtp = -1.0;
    workstation.mastering.lookaheadMs = 5.0;
    workstation.mastering.releaseMs = 80.0;
    workstation.mastering.oversampling = 4u;

    const auto workstationReport = processAudioWorkstationChain(chain, audio, workstation);
    if (!workstationReport.success) {
        error = workstationReport.failedStage.empty()
            ? workstationReport.message
            : workstationReport.failedStage + ": " + workstationReport.message;
        return false;
    }

    SampleQualityProfile qualityProfile;
    qualityProfile.truePeakCeilingDbtp = -1.0;
    qualityProfile.passingScore = 75u;
    qualityProfile.loudnessToleranceDb = 2.0;
    if (workstation.mastering.normalizeIntegratedLoudness)
        qualityProfile.targetIntegratedLufs = parameters.masteringTargetIntegratedLufs;
    const auto quality = analyzeSampleQuality(audio, qualityProfile);
    if (!quality.valid || !quality.passed) {
        error = "Creative pack audio quality gate rejected " + path.filename().string()
            + " (score " + std::to_string(quality.technicalScore) + "/100, "
            + toString(quality.grade) + ").";
        if (!quality.issues.empty())
            error += " First issue: " + quality.issues.front().code;
        return false;
    }

    ++qualitySummary.auditedAssets;
    qualitySummary.minimumTechnicalScore = std::min(
        qualitySummary.minimumTechnicalScore, quality.technicalScore);
    qualitySummary.maximumTruePeakDbtp = std::max(
        qualitySummary.maximumTruePeakDbtp, quality.truePeakDbtp);
    qualitySummary.maximumDcOffset = std::max(
        qualitySummary.maximumDcOffset, quality.dcOffset);

    WavExportOptions exportOptions{};
    exportOptions.sampleFormat = WavSampleFormat::Pcm24;
    exportOptions.normalizePeak = parameters.normalizePeak;
    exportOptions.normalizeTruePeak = parameters.normalizePeak;
    exportOptions.targetPeakDbfs = parameters.targetPeakDbfs;
    exportOptions.tpdfDither = parameters.tpdfDither;
    exportOptions.ditherSeed = deriveSeed(
        static_cast<std::uint32_t>(parameters.seed),
        static_cast<int>(exportOrdinal), SeedDomain::Noise);
    if (!writeWave(path, audio, error, exportOptions)) return false;
    files.push_back(path);
    return true;
}

bool writeMidiAsset(const std::filesystem::path& path, const AudioBuffer& audio,
                    int bpm, std::vector<std::filesystem::path>& files,
                    std::string& error) {
    if (audio.midiNotes.empty()) return true;
    if (!writeMidi(path, audio, bpm, error)) return false;
    files.push_back(path);
    return true;
}

bool writeManifest(const CreativePackSettings& settings,
                   const Parameters& parameters,
                   const CreativePackResult& result,
                   const std::filesystem::path& path,
                   std::string& error) {
    std::ofstream manifest(path, std::ios::binary | std::ios::trunc);
    if (!manifest) {
        error = "Не удалось создать creative_pack.json.";
        return false;
    }

    manifest << "{\n"
             << "  \"schema\": \"ventu.creative-pack.v1\",\n"
             << "  \"generator\": \"VentuSample Creative Pack Foundry\",\n"
             << "  \"pack_name\": \"" << jsonEscape(settings.packName) << "\",\n"
             << "  \"asset_domain\": \"" << domainName(settings.domain) << "\",\n"
             << "  \"generation_mode\": \"" << modeName(settings.mode) << "\",\n"
             << "  \"backend\": \"deterministic-procedural\",\n"
             << "  \"prompt_conditioning\": \"structured-recipe\",\n"
             << "  \"positive_prompt\": \"" << jsonEscape(result.positivePrompt) << "\",\n"
             << "  \"negative_prompt\": \"" << jsonEscape(result.negativePrompt) << "\",\n"
             << "  \"prompt_recipe\": {"
             << "\"concept\": \"" << jsonEscape(settings.promptRecipe.concept) << "\","
             << "\"mood\": \"" << jsonEscape(settings.promptRecipe.mood) << "\","
             << "\"sample_texture\": \"" << jsonEscape(settings.promptRecipe.sampleTexture) << "\","
             << "\"drum_feel\": \"" << jsonEscape(settings.promptRecipe.drumFeel) << "\","
             << "\"bass_character\": \"" << jsonEscape(settings.promptRecipe.bassCharacter) << "\","
             << "\"arrangement\": \"" << jsonEscape(settings.promptRecipe.arrangement) << "\","
             << "\"energy_percent\": " << settings.promptRecipe.energyPercent << ","
             << "\"swing_percent\": " << settings.promptRecipe.swingAmountPercent << ","
             << "\"grit_percent\": " << settings.promptRecipe.gritPercent << ","
             << "\"punch_percent\": " << settings.promptRecipe.punchPercent << "},\n"
             << "  \"seed\": " << result.seed << ",\n"
             << "  \"audio_quality\": {\n"
             << "    \"audio_format\": \"wav_pcm24_stereo\",\n"
             << "    \"dither\": " << (parameters.tpdfDither ? "\"tpdf\"" : "\"off\"") << ",\n"
             << "    \"living_enhancement\": " << (parameters.livingEnhancementEnabled ? "true" : "false") << ",\n"
             << "    \"true_peak_mastering\": " << (parameters.masteringEnabled ? "true" : "false") << ",\n"
             << "    \"integrated_loudness_normalization\": " << (parameters.masteringNormalizeIntegratedLoudness ? "true" : "false") << ",\n"
             << "    \"target_integrated_lufs\": " << parameters.masteringTargetIntegratedLufs << ",\n"
             << "    \"true_peak_ceiling_dbtp\": -1.0,\n"
             << "    \"oversampling\": 4,\n"
             << "    \"quality_gate\": \"technical-v1\",\n"
             << "    \"audited_files\": " << result.audioQuality.auditedAssets << ",\n"
             << "    \"minimum_technical_score\": " << result.audioQuality.minimumTechnicalScore << ",\n"
             << "    \"maximum_true_peak_dbtp\": " << result.audioQuality.maximumTruePeakDbtp << ",\n"
             << "    \"maximum_dc_offset\": " << result.audioQuality.maximumDcOffset << ",\n"
             << "    \"quality_gate_status\": \""
             << (result.audioQuality.auditedAssets > 0u ? "passed" : "not_applicable") << "\"\n"
             << "  },\n"
             << "  \"music\": {\n"
             << "    \"style\": \"" << jsonEscape(toString(parameters.style)) << "\",\n"
             << "    \"bpm\": " << parameters.bpm << ",\n"
             << "    \"key_root\": " << parameters.rootNote << ",\n"
             << "    \"scale\": \"" << jsonEscape(toString(parameters.scale)) << "\",\n"
             << "    \"bars\": " << parameters.bars << ",\n"
             << "    \"variations\": " << settings.musicVariations << ",\n"
             << "    \"sample_rate\": " << parameters.sampleRate << ",\n"
             << "    \"stems_included\": " << (settings.includeStems ? "true" : "false") << ",\n"
             << "    \"midi_included\": " << (settings.includeMidi ? "true" : "false") << "\n"
             << "  },\n";

    if (result.referenceAnalyzed) {
        manifest << "  \"reference_analysis\": {\n"
                 << "    \"source_file\": \"" << jsonEscape(settings.referencePath.filename().string()) << "\",\n"
                 << "    \"estimated_bpm\": " << result.reference.estimatedBpm << ",\n"
                 << "    \"tempo_confidence\": " << result.reference.tempoConfidence << ",\n"
                 << "    \"recommended_swing_percent\": " << result.reference.recommendedSwingPercent << ",\n"
                 << "    \"groove_confidence\": " << result.reference.grooveConfidence << ",\n"
                 << "    \"root_note\": " << result.reference.rootNote << ",\n"
                 << "    \"scale\": \"" << jsonEscape(toString(result.reference.scale)) << "\",\n"
                 << "    \"key_confidence\": " << result.reference.keyConfidence << ",\n"
                 << "    \"low_band_ratio\": " << result.reference.lowBandRatio << ",\n"
                 << "    \"mid_band_ratio\": " << result.reference.midBandRatio << ",\n"
                 << "    \"high_band_ratio\": " << result.reference.highBandRatio << ",\n"
                 << "    \"transients_per_second\": " << result.reference.transientsPerSecond << "\n"
                 << "  },\n";
    } else {
        manifest << "  \"reference_analysis\": null,\n";
    }

    manifest << "  \"files\": [\n";
    for (std::size_t index = 0; index < result.files.size(); ++index) {
        const auto relative = std::filesystem::relative(result.files[index], result.packDirectory);
        manifest << "    \"" << jsonEscape(relative.generic_string()) << "\""
                 << (index + 1u == result.files.size() ? "\n" : ",\n");
    }
    manifest << "  ]\n}\n";
    manifest.flush();
    if (!manifest.good()) {
        error = "Ошибка записи creative_pack.json.";
        return false;
    }
    return true;
}

} // namespace

bool generateCreativePack(const CreativePackSettings& settings,
                          CreativePackResult& result) {
    result = {};
    if (settings.outputDirectory.empty()) {
        result.error = "Выбери локальную папку экспорта.";
        return false;
    }
    if (settings.packName.empty() || settings.packName.size() > 120u) {
        result.error = "Название пака должно содержать от 1 до 120 байт.";
        return false;
    }
    if (settings.musicVariations < 1 || settings.musicVariations > 16) {
        result.error = "Количество музыкальных вариантов должно быть от 1 до 16.";
        return false;
    }
    if (settings.mode == CreativePackMode::Reference && settings.referencePath.empty()) {
        result.error = "Для режима «По референсу» выбери PCM16 WAV.";
        return false;
    }

    result.seed = makeSeed(settings.seed);
    Parameters parameters = settings.music;
    parameters.target = Target::FullLoop;
    parameters.variations = settings.musicVariations;
    parameters.seed = static_cast<int>(result.seed & 0x7fffffffu);
    parameters.exportMidi = settings.includeMidi;

    AudioBuffer referenceAudio;
    const AudioBuffer* referencePtr = nullptr;
    if (settings.mode == CreativePackMode::Random) {
        randomizeParameters(parameters, result.seed);
        parameters.exportMidi = settings.includeMidi;
    } else if (settings.mode == CreativePackMode::Reference) {
        std::string referenceError;
        referenceAudio = loadWave(settings.referencePath, referenceError);
        if (referenceAudio.samples.empty()) {
            result.error = referenceError;
            return false;
        }
        if (!analyzeReference(referenceAudio, result.reference, referenceError)) {
            result.error = referenceError;
            return false;
        }
        result.referenceAnalyzed = true;
        applyReference(result.reference, parameters, settings.referenceOptions);
        if (settings.referenceOptions.useReferenceAsChopSource) {
            parameters.sourceSamplePath = settings.referencePath.string();
            parameters.sourceMixPercent = std::clamp(
                settings.referenceOptions.referenceMixPercent, 0, 100);
            referencePtr = &referenceAudio;
        }
    }

    parameters.target = Target::FullLoop;
    parameters.variations = settings.musicVariations;
    parameters.seed = static_cast<int>(result.seed & 0x7fffffffu);
    parameters.exportMidi = settings.includeMidi;
    if (!applyCreativePromptRecipe(settings.promptRecipe, parameters, result.error)) return false;
    CreativePromptDocument promptDocument;
    if (!buildCreativePrompt(settings.promptRecipe, parameters, promptDocument, result.error)) return false;
    result.positivePrompt = settings.positivePrompt.empty() ? promptDocument.positive : settings.positivePrompt;
    result.negativePrompt = settings.negativePrompt.empty() ? promptDocument.negative : settings.negativePrompt;
    if (result.positivePrompt.empty() || result.positivePrompt.size() > 4000u ||
        result.negativePrompt.size() > 1200u) {
        result.error = "Positive prompt must be 1..4000 bytes and negative prompt at most 1200 bytes.";
        return false;
    }
    if (const auto issue = validate(parameters); !issue.empty()) {
        result.error = issue;
        return false;
    }

    const double musicDurationSeconds = 60.0 / static_cast<double>(parameters.bpm)
        * 4.0 * static_cast<double>(parameters.bars);
    const double musicOutputCount = settings.includeMusic
        ? static_cast<double>(settings.musicVariations) *
            (settings.includeStems ? 4.0 : 1.0)
        : 0.0;
    const double oneShotOutputCount = settings.includeOneShots
        ? static_cast<double>(settings.musicVariations) * 8.0
        : 0.0;
    const double musicBytes = musicDurationSeconds * parameters.sampleRate
        * 6.0 * musicOutputCount;
    const double oneShotBytes = 1.35 * parameters.sampleRate
        * 6.0 * oneShotOutputCount;
    const int cineForgeRate = parameters.sampleRate == 96000 ? 96000 : 48000;
    const double cineForgeEstimate = settings.includeCineForge
        ? 140.0 * 1024.0 * 1024.0 * static_cast<double>(cineForgeRate) / 96000.0
        : 0.0;
    if (musicBytes + oneShotBytes + cineForgeEstimate > 512.0 * 1024.0 * 1024.0) {
        result.error = "Расчётный объём полного creative pack превышает лимит 512 МиБ. "
            "Уменьши длину, число вариаций или отключи ненужные слои.";
        return false;
    }

    result.packDirectory = settings.outputDirectory /
        (packSlug(settings.packName) + "_seed_" + std::to_string(result.seed));
    std::error_code existsError;
    if (std::filesystem::exists(result.packDirectory, existsError) || existsError) {
        result.error = "Папка пака уже существует или её нельзя проверить. Существующие результаты не перезаписываются.";
        result.packDirectory.clear();
        return false;
    }
    if (!makeDirectory(result.packDirectory, result.error)) {
        result.packDirectory.clear();
        return false;
    }

    const auto musicDirectory = result.packDirectory / "Music";
    const auto stemsDirectory = result.packDirectory / "Stems";
    const auto oneShotsDirectory = result.packDirectory / "OneShots";
    const auto soundEffectsDirectory = result.packDirectory / "SoundFX";
    const auto promptsDirectory = result.packDirectory / "Prompts";
    if (!makeDirectory(musicDirectory, result.error) || !makeDirectory(stemsDirectory, result.error) ||
        !makeDirectory(oneShotsDirectory, result.error) || !makeDirectory(soundEffectsDirectory, result.error) ||
        !makeDirectory(promptsDirectory, result.error)) return false;
    const auto positivePromptPath = promptsDirectory / "positive_prompt.txt";
    const auto negativePromptPath = promptsDirectory / "negative_prompt.txt";
    {
        std::ofstream positiveFile(positivePromptPath, std::ios::binary | std::ios::trunc);
        std::ofstream negativeFile(negativePromptPath, std::ios::binary | std::ios::trunc);
        if (!positiveFile || !negativeFile) { result.error = "Не удалось создать файлы prompt-рецепта."; return false; }
        positiveFile << result.positivePrompt << static_cast<char>(10);
        negativeFile << result.negativePrompt << static_cast<char>(10);
        if (!positiveFile.good() || !negativeFile.good()) { result.error = "Ошибка записи файлов prompt-рецепта."; return false; }
    }
    result.files.push_back(positivePromptPath);
    result.files.push_back(negativePromptPath);

    std::size_t exportOrdinal = 0u;
    for (int variation = 0; variation < settings.musicVariations && settings.includeMusic; ++variation) {
        Parameters current = parameters;
        current.seed = static_cast<int>(deriveSeed(result.seed, variation, SeedDomain::Pattern)
            & 0x7fffffffu);
        auto fullMix = render(current, variation, {}, referencePtr);
        if (fullMix.samples.empty()) {
            result.error = "Музыкальный движок вернул пустой full-mix.";
            return false;
        }

        std::ostringstream filename;
        filename << "Music_" << std::setw(2) << std::setfill('0') << (variation + 1) << ".wav";
        const auto mixPath = musicDirectory / filename.str();
        if (!writeAudio(mixPath, fullMix, current, variation, exportOrdinal++,
                        result.audioQuality, result.files, result.error)) return false;

        if (settings.includeMidi) {
            auto midiPath = mixPath;
            midiPath.replace_extension(".mid");
            if (!writeMidiAsset(midiPath, fullMix, current.bpm,
                                result.files, result.error)) return false;
        }

        if (settings.includeStems) {
            const std::array<std::pair<Target, const char*>, 3> stemTargets{{
                {Target::Drums, "Drums"},
                {Target::Bass, "Bass"},
                {Target::Melody, "Melody"}
            }};
            for (const auto& [target, stemName] : stemTargets) {
                Parameters stemParameters = current;
                stemParameters.target = target;
                stemParameters.exportMidi = false;
                AudioBuffer stem;
                if (target == Target::Melody) {
                    stem = render(stemParameters, variation, {}, referencePtr);
                } else {
                    stemParameters.sourceMixPercent = 0;
                    stem = render(stemParameters, variation);
                }
                if (stem.samples.empty()) {
                    result.error = std::string("Не удалось создать stem: ") + stemName;
                    return false;
                }
                std::ostringstream stemFilename;
                stemFilename << stemName << "_" << std::setw(2) << std::setfill('0')
                             << (variation + 1) << ".wav";
                if (!writeAudio(stemsDirectory / stemFilename.str(), stem,
                                stemParameters, variation, exportOrdinal++,
                                result.audioQuality, result.files, result.error)) return false;
            }
        }
    }

    if (settings.includeOneShots) {
        Parameters kitParameters = parameters;
        kitParameters.target = Target::OneShotKit;
        kitParameters.exportMidi = false;
        const std::array<const char*, 8> hitNames{
            "kick", "snare", "hat", "clap", "rim", "perc", "bass", "pluck"
        };
        for (int variation = 0; variation < settings.musicVariations; ++variation) {
            for (const char* hit : hitNames) {
                auto audio = render(kitParameters, variation, hit);
                if (audio.samples.empty()) {
                    result.error = std::string("Не удалось создать one-shot: ") + hit;
                    return false;
                }
                std::ostringstream filename;
                filename << hit << "_" << std::setw(2) << std::setfill('0')
                         << (variation + 1) << ".wav";
                if (!writeAudio(oneShotsDirectory / filename.str(), audio,
                                kitParameters, variation, exportOrdinal++,
                                result.audioQuality, result.files, result.error)) return false;
            }
        }
    }

    if (settings.includeCineForge) {
        CineForgeSettings effects;
        effects.scenePrompt = settings.packName + " / " + domainName(settings.domain)
            + " / procedural sound design";
        effects.bpm = parameters.bpm;
        effects.rootNote = parameters.rootNote;
        effects.bars = parameters.bars;
        effects.packSize = 12;
        effects.seed = result.seed;
        effects.sampleRate = parameters.sampleRate == 22050 || parameters.sampleRate == 44100
            ? 48000 : parameters.sampleRate;
        effects.encoding = CineForgeEncoding::Pcm24;
        effects.domain = settings.domain;
        effects.outputDirectory = soundEffectsDirectory;

        CineForgeResult soundResult;
        if (!generateCineForgePack(effects, soundResult)) {
            result.error = soundResult.error;
            return false;
        }
        result.previewPath = soundResult.previewPath;
        result.files.push_back(soundResult.manifestPath);
        result.files.push_back(soundResult.previewPath);
        for (const auto& asset : soundResult.assets)
            result.files.insert(result.files.end(), asset.files.begin(), asset.files.end());
    }

    result.manifestPath = result.packDirectory / "creative_pack.json";
    if (!writeManifest(settings, parameters, result, result.manifestPath, result.error))
        return false;
    result.files.push_back(result.manifestPath);
    result.success = true;
    return true;
}

} // namespace ventu
