#include "creative_pack.hpp"
#include "sovereign_beat_77.hpp"

#include "audio_workstation.hpp"
#include "pack_manifest.hpp"
#include "sample_quality.hpp"
#include "wav_probe.hpp"


#include <algorithm>
#include <array>
#include <cctype>
#include <fstream>
#include <iomanip>
#include <iterator>
#include <random>
#include <sstream>
#include <set>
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

struct StagingDirectoryGuard {
    std::filesystem::path path;
    bool committed{false};

    ~StagingDirectoryGuard() {
        if (!committed && !path.empty()) {
            std::error_code ignored;
            std::filesystem::remove_all(path, ignored);
        }
    }
};

bool makeDirectory(const std::filesystem::path& path, std::string& error) {
    std::error_code ec;
    if (!std::filesystem::create_directories(path, ec) && ec) {
        error = "Не удалось создать папку " + path.string() + ": " + ec.message();
        return false;
    }
    return true;
}

void recordAutomaticRepair(CreativePackQualitySummary& summary,
                           const std::filesystem::path& file,
                           const std::vector<std::string>& actions) {
    if (actions.empty()) return;
    if (std::find(summary.automaticallyRepairedFiles.begin(),
                  summary.automaticallyRepairedFiles.end(), file) ==
        summary.automaticallyRepairedFiles.end()) {
        summary.automaticallyRepairedFiles.push_back(file);
    }
    summary.automaticallyRepairedAssets = summary.automaticallyRepairedFiles.size();

    auto record = std::find_if(
        summary.automaticRepairRecords.begin(), summary.automaticRepairRecords.end(),
        [&](const CreativePackRepairRecord& candidate) {
            return candidate.filePath == file;
        });
    if (record == summary.automaticRepairRecords.end()) {
        summary.automaticRepairRecords.push_back({file, {}});
        record = std::prev(summary.automaticRepairRecords.end());
    }
    for (const auto& action : actions) {
        if (std::find(record->actions.begin(), record->actions.end(), action) ==
            record->actions.end()) {
            record->actions.push_back(action);
        }
    }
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
    qualityProfile.truePeakCeilingDbtp = -1.15;
    qualityProfile.maximumDcOffset = 0.0045;
    qualityProfile.passingScore = 75u;
    qualityProfile.loudnessToleranceDb = 2.0;
    if (workstation.mastering.normalizeIntegratedLoudness)
        qualityProfile.targetIntegratedLufs = parameters.masteringTargetIntegratedLufs;
    const auto repair = repairSampleQualityAutomatically(audio, qualityProfile);
    const auto& quality = repair.changed ? repair.after : repair.before;
    if (!quality.valid || !quality.passed ||
        quality.truePeakDbtp > qualityProfile.truePeakCeilingDbtp + 0.03 ||
        quality.dcOffset > qualityProfile.maximumDcOffset + 1.0e-6) {
        error = "Creative pack automatic quality gate rejected " + path.filename().string()
            + " (score " + std::to_string(quality.technicalScore) + "/100, "
            + toString(quality.grade) + ").";
        if (!quality.issues.empty())
            error += " First issue: " + quality.issues.front().code;
        if (!repair.message.empty()) error += " " + repair.message;
        return false;
    }

    ++qualitySummary.auditedAssets;
    if (repair.changed)
        recordAutomaticRepair(qualitySummary, path, repair.actions);
    qualitySummary.minimumTechnicalScore = std::min(
        qualitySummary.minimumTechnicalScore, quality.technicalScore);
    qualitySummary.maximumTruePeakDbtp = std::max(
        qualitySummary.maximumTruePeakDbtp, quality.truePeakDbtp);
    qualitySummary.maximumDcOffset = std::max(
        qualitySummary.maximumDcOffset, quality.dcOffset);

    WavExportOptions exportOptions{};
    exportOptions.sampleFormat = WavSampleFormat::Pcm24;
    exportOptions.normalizePeak = parameters.normalizePeak;
    exportOptions.normalizeTruePeak = true;
    exportOptions.truePeakCeilingDbtp = qualityProfile.truePeakCeilingDbtp;
    exportOptions.targetPeakDbfs = parameters.targetPeakDbfs;
    exportOptions.tpdfDither = parameters.tpdfDither;
    exportOptions.ditherSeed = deriveSeed(
        static_cast<std::uint32_t>(parameters.seed),
        static_cast<int>(exportOrdinal), SeedDomain::Noise);
    if (!writeWave(path, audio, error, exportOptions)) return false;
    files.push_back(path);
    return true;
}

bool auditGeneratedPackAudio(CreativePackResult& result, std::string& error) {
    namespace fs = std::filesystem;
    std::error_code ec;
    std::vector<fs::path> audioFiles;

    for (fs::recursive_directory_iterator it(result.packDirectory, ec), end;
         it != end; it.increment(ec)) {
        if (ec) {
            error = "Не удалось полностью просканировать аудиофайлы пака: " + ec.message();
            return false;
        }
        const auto& entry = *it;
        if (entry.is_symlink(ec)) {
            error = "Пак содержит символическую ссылку; выпуск аудио-подтверждения запрещён.";
            return false;
        }
        if (ec) {
            error = "Не удалось проверить запись пака: " + ec.message();
            return false;
        }
        if (!entry.is_regular_file(ec)) {
            if (ec) {
                error = "Не удалось проверить тип файла пака: " + ec.message();
                return false;
            }
            continue;
        }

        auto extension = entry.path().extension().string();
        std::transform(extension.begin(), extension.end(), extension.begin(),
            [](unsigned char value) { return static_cast<char>(std::tolower(value)); });
        if (extension == ".wav") audioFiles.push_back(entry.path());
        if (audioFiles.size() > pack::MaxAssets) {
            error = "Количество WAV-файлов превышает безопасный лимит манифеста.";
            return false;
        }
    }
    if (ec) {
        error = "Ошибка обхода файлов пака: " + ec.message();
        return false;
    }
    if (audioFiles.empty()) {
        error = "В паке нет WAV-ассетов: техническое подтверждение выдать невозможно.";
        return false;
    }

    std::sort(audioFiles.begin(), audioFiles.end());
    result.audioQuality.postExportAssets.clear();
    result.audioQuality.postExportVerifiedAssets = 0u;
    result.audioQuality.postExportMinimumTechnicalScore = 100u;
    result.audioQuality.postExportMaximumTruePeakDbtp = -120.0;
    result.audioQuality.postExportMaximumDcOffset = 0.0;
    result.audioQuality.postExportAuditPassed = false;

    SampleQualityProfile profile;
    profile.truePeakCeilingDbtp = -1.15;
    profile.maximumDcOffset = 0.0045;
    profile.passingScore = 75u;
    profile.targetIntegratedLufs.reset(); // Individual samples are not loudness-normalized by default.

    for (const auto& file : audioFiles) {
        const auto probe = audio::probeWav(file);
        if (!probe) {
            error = "WAV read-back rejected " + file.filename().string()
                + ": " + probe.message;
            return false;
        }
        const auto& info = probe.info;
        const bool supportedRate = info.sampleRate == 44100u ||
            info.sampleRate == 48000u || info.sampleRate == 96000u;
        if (info.encoding != audio::WavEncoding::PcmInteger ||
            info.bitsPerSample != 24u || !supportedRate ||
            info.channels == 0u || info.channels > 2u) {
            error = "WAV does not match the Sample Pack Production profile (linear PCM24, "
                "44.1/48/96 kHz, mono/stereo): " + file.filename().string();
            return false;
        }

        std::string decodeError;
        auto decoded = loadWave(file, decodeError);
        if (decoded.samples.empty()) {
            error = "Exported WAV could not be decoded for read-back: "
                + file.filename().string() + ": " + decodeError;
            return false;
        }
        if (decoded.sampleRate != static_cast<int>(info.sampleRate) ||
            decoded.channels != static_cast<int>(info.channels) ||
            decoded.frames() != info.totalFrames) {
            error = "WAV header and decoded PCM disagree after export: "
                + file.filename().string();
            return false;
        }

        const auto repair = repairSampleQualityAutomatically(decoded, profile);
        if (repair.changed) {
            WavExportOptions repairExport;
            repairExport.sampleFormat = WavSampleFormat::Pcm24;
            repairExport.normalizePeak = false;
            repairExport.normalizeTruePeak = false;
            repairExport.tpdfDither = false;
            if (!writeWave(file, decoded, error, repairExport)) {
                error = "Automatic post-export repair could not rewrite "
                    + file.filename().string() + ": " + error;
                return false;
            }
            decodeError.clear();
        } else if (!repair.before.passed) {
            error = "Post-export quality gate rejected " + file.filename().string()
                + " (score " + std::to_string(repair.before.technicalScore) + "/100, "
                + toString(repair.before.grade) + "): " + repair.message;
            if (!repair.before.issues.empty())
                error += " First issue: " + repair.before.issues.front().code;
            return false;
        }

        // Certify only a second read of the final bytes. A repair never inherits
        // the pre-write measurement or digest of the file it replaced.
        const auto finalProbe = audio::probeWav(file);
        if (!finalProbe) {
            error = "Final repaired WAV failed structural read-back: "
                + file.filename().string() + ": " + finalProbe.message;
            return false;
        }
        const auto& finalInfo = finalProbe.info;
        if (finalInfo.encoding != audio::WavEncoding::PcmInteger ||
            finalInfo.bitsPerSample != 24u || finalInfo.sampleRate != info.sampleRate ||
            finalInfo.channels != info.channels) {
            error = "Final WAV no longer matches the PCM24 delivery profile: "
                + file.filename().string();
            return false;
        }

        decodeError.clear();
        decoded = loadWave(file, decodeError);
        if (decoded.samples.empty() ||
            decoded.sampleRate != static_cast<int>(finalInfo.sampleRate) ||
            decoded.channels != static_cast<int>(finalInfo.channels) ||
            decoded.frames() != finalInfo.totalFrames) {
            error = "Final repaired WAV failed a second decode/frame check: "
                + file.filename().string() + ": " + decodeError;
            return false;
        }

        const auto quality = analyzeSampleQuality(decoded, profile);
        if (!quality.valid || !quality.passed || !quality.converged ||
            quality.roundSafetyCapReached ||
            quality.truePeakDbtp > profile.truePeakCeilingDbtp + 0.03 ||
            quality.dcOffset > profile.maximumDcOffset + 1.0e-6) {
            error = "Final post-export quality gate rejected " + file.filename().string()
                + " (score " + std::to_string(quality.technicalScore) + "/100, "
                + toString(quality.grade) + ", estimated true peak "
                + std::to_string(quality.truePeakDbtp) + " dBTP).";
            if (!quality.issues.empty())
                error += " First issue: " + quality.issues.front().code;
            return false;
        }

        if (repair.changed)
            recordAutomaticRepair(result.audioQuality, file, repair.actions);
        pack::FileDigest digest;
        std::string digestError;
        if (!pack::sha256File(file, digest, digestError) ||
            !pack::validSha256(digest.sha256) || digest.byteSize != finalInfo.fileBytes) {
            error = "Post-export SHA-256 verification failed for "
                + file.filename().string() + ": " + digestError;
            return false;
        }

        std::string relativeError;
        const auto relative = fs::relative(file, result.packDirectory, ec);
        if (ec || relative.empty() || relative.is_absolute()) {
            error = "Не удалось безопасно определить относительный путь аудио-ассета.";
            return false;
        }
        (void)relativeError;

        CreativePackAudioEvidence evidence;
        evidence.relativePath = relative.generic_string();
        evidence.sha256 = digest.sha256;
        evidence.fileBytes = digest.byteSize;
        evidence.frames = finalInfo.totalFrames;
        evidence.sampleRateHz = finalInfo.sampleRate;
        evidence.channels = finalInfo.channels;
        evidence.bitsPerSample = finalInfo.bitsPerSample;
        evidence.technicalScore = quality.technicalScore;
        evidence.grade = toString(quality.grade);
        evidence.sampleFormat = "pcm24";
        evidence.samplePeakDbfs = quality.samplePeakDbfs;
        evidence.truePeakEstimateDbtp = quality.truePeakDbtp;
        evidence.rmsDbfs = quality.rmsDbfs;
        evidence.dcOffset = quality.dcOffset;
        evidence.automaticRepairs = repair.actions;
        const auto priorRepair = std::find_if(
            result.audioQuality.automaticRepairRecords.begin(),
            result.audioQuality.automaticRepairRecords.end(),
            [&](const CreativePackRepairRecord& record) {
                return record.filePath == file;
            });
        if (priorRepair != result.audioQuality.automaticRepairRecords.end()) {
            for (const auto& action : priorRepair->actions) {
                if (std::find(evidence.automaticRepairs.begin(),
                              evidence.automaticRepairs.end(), action) ==
                    evidence.automaticRepairs.end()) {
                    evidence.automaticRepairs.push_back(action);
                }
            }
        }
        result.audioQuality.postExportMinimumTechnicalScore = std::min(
            result.audioQuality.postExportMinimumTechnicalScore, quality.technicalScore);
        result.audioQuality.postExportMaximumTruePeakDbtp = std::max(
            result.audioQuality.postExportMaximumTruePeakDbtp, quality.truePeakDbtp);
        result.audioQuality.postExportMaximumDcOffset = std::max(
            result.audioQuality.postExportMaximumDcOffset, quality.dcOffset);
        result.audioQuality.postExportAssets.push_back(std::move(evidence));
        ++result.audioQuality.postExportVerifiedAssets;

        if (std::find(result.files.begin(), result.files.end(), file) == result.files.end())
            result.files.push_back(file);
    }

    result.audioQuality.postExportAuditPassed =
        result.audioQuality.postExportVerifiedAssets == audioFiles.size() &&
        result.audioQuality.postExportAssets.size() == audioFiles.size();
    if (!result.audioQuality.postExportAuditPassed) {
        error = "Post-export assurance did not verify every WAV asset.";
        return false;
    }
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
             << "  \"automatic_best_mode\": " << (result.automaticBestMode ? "true" : "false") << ",\n"
             << "  \"automatic_release\": {\n"
             << "    \"human_approval_required\": false,\n"
             << "    \"eligible\": " << (result.automaticReleaseEligible ? "true" : "false") << ",\n"
             << "    \"disposition\": \"" << result.automaticReleaseDisposition << "\",\n"
             << "    \"external_source_inputs\": " << result.sourcePolicy.externalSourceInputs << ",\n"
             << "    \"policy_reasons\": [";
    for (std::size_t index = 0; index < result.sourcePolicy.blockedReasons.size(); ++index) {
        if (index != 0u) manifest << ", ";
        manifest << "\"" << jsonEscape(result.sourcePolicy.blockedReasons[index]) << "\"";
    }
    manifest << "]\n"
             << "  },\n"
             << "  \"audio_quality\": {\n"
             << "    \"audio_format\": \"wav_pcm24_stereo\",\n"
             << "    \"dither\": " << (parameters.tpdfDither ? "\"tpdf\"" : "\"off\"") << ",\n"
             << "    \"living_enhancement\": " << (parameters.livingEnhancementEnabled ? "true" : "false") << ",\n"
             << "    \"true_peak_mastering\": " << (parameters.masteringEnabled ? "true" : "false") << ",\n"
             << "    \"integrated_loudness_normalization\": " << (parameters.masteringNormalizeIntegratedLoudness ? "true" : "false") << ",\n"
             << "    \"target_integrated_lufs\": " << parameters.masteringTargetIntegratedLufs << ",\n"
             << "    \"true_peak_ceiling_dbtp\": -1.0,\n"
             << "    \"mastering_oversampling\": 4,\n"
             << "    \"automatic_repair_oversampling\": 8,\n"
             << "    \"quality_gate\": \"technical-v1\",\n"
             << "    \"audited_files\": " << result.audioQuality.auditedAssets << ",\n"
             << "    \"automatically_repaired_assets\": " << result.audioQuality.automaticallyRepairedAssets << ",\n"
             << "    \"minimum_technical_score\": " << result.audioQuality.minimumTechnicalScore << ",\n"
             << "    \"maximum_true_peak_dbtp\": " << result.audioQuality.maximumTruePeakDbtp << ",\n"
             << "    \"maximum_dc_offset\": " << result.audioQuality.maximumDcOffset << ",\n"
             << "    \"quality_gate_status\": \""
             << (result.audioQuality.postExportAuditPassed ? "passed" : "failed") << "\",\n"
             << "    \"pre_export_audited_assets\": " << result.audioQuality.auditedAssets << ",\n"
             << "    \"post_export_verified_assets\": " << result.audioQuality.postExportVerifiedAssets << ",\n"
             << "    \"post_export_minimum_technical_score\": " << result.audioQuality.postExportMinimumTechnicalScore << ",\n"
             << "    \"post_export_maximum_true_peak_estimate_dbtp\": " << result.audioQuality.postExportMaximumTruePeakDbtp << ",\n"
             << "    \"post_export_maximum_dc_offset\": " << result.audioQuality.postExportMaximumDcOffset << "\n"
             << "  },\n"
             << "  \"industry_assurance\": {\n"
             << "    \"schema\": \"ventusample.industry-assurance.v1\",\n"
             << "    \"profile_id\": \"sample_pack_production_2026\",\n"
             << "    \"policy_version\": 1,\n"
             << "    \"automatic_best_mode\": true,\n"
             << "    \"human_approval_required\": false,\n"
             << "    \"automatic_release_eligible\": " << (result.automaticReleaseEligible ? "true" : "false") << ",\n"
             << "    \"automatic_release_disposition\": \"" << result.automaticReleaseDisposition << "\",\n"
             << "    \"external_source_inputs\": " << result.sourcePolicy.externalSourceInputs << ",\n"
             << "    \"policy_reasons\": [";
    for (std::size_t index = 0; index < result.sourcePolicy.blockedReasons.size(); ++index) {
        if (index != 0u) manifest << ", ";
        manifest << "\"" << jsonEscape(result.sourcePolicy.blockedReasons[index]) << "\"";
    }
    manifest << "],\n"
             << "    \"technical_disposition\": \""
             << (result.audioQuality.postExportAuditPassed ? "conformant" : "not_certified") << "\",\n"
             << "    \"distribution_disposition\": \""
             << (result.automaticReleaseEligible ? "ready_for_automatic_distribution" : "blocked_unverified_external_source") << "\",\n"
             << "    \"rights_status\": \""
             << (result.automaticReleaseEligible ? "generated_only" : "blocked_unverified_external_source") << "\",\n"
             << "    \"rights_note\": \"Automatic generated-only policy: external audio, reference samples and custom instrument recipes are blocked without a machine-verifiable source-rights contract. This is not a third-party legal certification.\",\n"
             << "    \"human_approval_required\": false,\n"
             << "    \"automatic_release_eligible\": " << (result.automaticReleaseEligible ? "true" : "false") << ",\n"
             << "    \"external_source_inputs\": " << result.sourcePolicy.externalSourceInputs << ",\n"
             << "    \"verification_method\": [\"wav_probe\", \"full_decode_readback\", \"sample_quality_gate\", \"sha256_file\"],\n"
             << "    \"summary\": {\n"
             << "      \"audio_assets_total\": " << result.audioQuality.postExportAssets.size() << ",\n"
             << "      \"post_export_verified_assets\": " << result.audioQuality.postExportVerifiedAssets << ",\n"
             << "      \"failed_assets\": 0,\n"
             << "      \"sha256_failures\": 0,\n"
             << "      \"automatically_repaired_assets\": " << result.audioQuality.automaticallyRepairedAssets << ",\n"
             << "      \"automatic_release_eligible\": " << (result.automaticReleaseEligible ? "true" : "false") << ",\n"
             << "      \"minimum_technical_score\": " << result.audioQuality.postExportMinimumTechnicalScore << ",\n"
             << "      \"maximum_true_peak_estimate_dbtp\": " << result.audioQuality.postExportMaximumTruePeakDbtp << ",\n"
             << "      \"true_peak_ceiling_dbtp\": -1.0,\n"
             << "      \"format_profile_pass\": true,\n"
             << "      \"native_quality_pass\": true\n"
             << "    },\n"
             << "    \"assets\": [\n";
    for (std::size_t index = 0; index < result.audioQuality.postExportAssets.size(); ++index) {
        const auto& asset = result.audioQuality.postExportAssets[index];
        manifest << "      {\n"
                 << "        \"path\": \"" << jsonEscape(asset.relativePath) << "\",\n"
                 << "        \"sha256\": \"" << asset.sha256 << "\",\n"
                 << "        \"file_bytes\": " << asset.fileBytes << ",\n"
                 << "        \"sample_rate_hz\": " << asset.sampleRateHz << ",\n"
                 << "        \"channels\": " << asset.channels << ",\n"
                 << "        \"frames\": " << asset.frames << ",\n"
                 << "        \"sample_format\": \"" << asset.sampleFormat << "\",\n"
                 << "        \"bit_depth\": " << asset.bitsPerSample << ",\n"
                 << "        \"technical_score\": " << asset.technicalScore << ",\n"
                 << "        \"grade\": \"" << jsonEscape(asset.grade) << "\",\n"
                 << "        \"sample_peak_dbfs\": " << asset.samplePeakDbfs << ",\n"
                 << "        \"true_peak_estimate_dbtp\": " << asset.truePeakEstimateDbtp << ",\n"
                 << "        \"rms_dbfs\": " << asset.rmsDbfs << ",\n"
                 << "        \"dc_offset\": " << asset.dcOffset << ",\n"
                 << "        \"automatic_repairs\": [";
        for (std::size_t repair = 0; repair < asset.automaticRepairs.size(); ++repair) {
            if (repair != 0u) manifest << ", ";
            manifest << "\"" << jsonEscape(asset.automaticRepairs[repair]) << "\"";
        }
        manifest << "]\n"
                 << "      }" << (index + 1u == result.audioQuality.postExportAssets.size() ? "\n" : ",\n");
    }
    manifest << "    ]\n"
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

    manifest << "  \"sovereign_beat\": "
             << buildSovereignBeat77Manifest(
                    parameters,
                    (settings.includeMusic || settings.includeStems || settings.includeMidi || settings.includeOneShots),
                    settings.includeStems,
                    settings.includeMidi,
                    settings.includeOneShots,
                    settings.includeCineForge)
             << ",\n";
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

CreativePackSourcePolicyReport evaluateCreativePackSourcePolicy(
    const Parameters& parameters,
    const std::filesystem::path& referenceAudioPath) {
    CreativePackSourcePolicyReport report;
    std::set<std::string> uniqueSources;

    const auto addSource = [&](const std::string& value, const char* reason) {
        if (value.empty()) return;
        const auto normalized = std::filesystem::path(value).lexically_normal().generic_string();
        if (!uniqueSources.insert(normalized).second) return;
        report.blockedReasons.emplace_back(reason);
    };

    const auto addPath = [&](const std::filesystem::path& value, const char* reason) {
        if (value.empty()) return;
        const auto normalized = value.lexically_normal().generic_string();
        if (!uniqueSources.insert(normalized).second) return;
        report.blockedReasons.emplace_back(reason);
    };

    addSource(parameters.sourceSamplePath, "external_audio_sample_input");
    addSource(parameters.proceduralInstrumentPath, "external_instrument_recipe_input");
    addPath(referenceAudioPath, "external_reference_audio_input");

    report.externalSourceInputs = report.blockedReasons.size();
    report.eligible = report.externalSourceInputs == 0u;
    return report;
}

bool generateCreativePack(const CreativePackSettings& settings,
                          CreativePackResult& result) {
    result = {};
    result.automaticBestMode = true;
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

    // Automatic best mode selects a profile-compatible production rate.
    // Unsupported legacy rates are promoted to the broadly compatible 48 kHz target.
    if (parameters.sampleRate != 44100 && parameters.sampleRate != 48000 &&
        parameters.sampleRate != 96000) {
        parameters.sampleRate = 48000;
        parameters.lowPassHz = std::min(
            parameters.lowPassHz,
            static_cast<int>(static_cast<double>(parameters.sampleRate) * 0.45));
    }

    if (const auto issue = validate(parameters); !issue.empty()) {
        result.error = issue;
        return false;
    }

    result.sourcePolicy = evaluateCreativePackSourcePolicy(parameters, settings.referencePath);
    result.automaticReleaseEligible = result.sourcePolicy.eligible;
    result.automaticReleaseDisposition = result.automaticReleaseEligible
        ? "eligible_generated_only_policy"
        : "blocked_unverified_external_source";

    const double musicDurationSeconds = 60.0 / static_cast<double>(parameters.bpm)
        * 4.0 * static_cast<double>(parameters.bars);
    const double musicOutputCount = settings.includeMusic
        ? static_cast<double>(settings.musicVariations) *
            (settings.includeStems ? 4.0 : 1.0)
        : 0.0;
    const double oneShotOutputCount = settings.includeOneShots
        ? static_cast<double>(settings.musicVariations) * 16.0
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

    std::error_code outputError;
    std::filesystem::create_directories(settings.outputDirectory, outputError);
    if (outputError || !std::filesystem::is_directory(settings.outputDirectory, outputError) || outputError) {
        result.error = "Не удалось создать или проверить папку экспорта: " + outputError.message();
        return false;
    }

    const auto finalPackDirectory = settings.outputDirectory /
        (packSlug(settings.packName) + "_seed_" + std::to_string(result.seed));
    auto stagingDirectory = finalPackDirectory;
    stagingDirectory += ".staging";
    std::error_code existsError;
    if (std::filesystem::exists(finalPackDirectory, existsError) || existsError ||
        std::filesystem::exists(stagingDirectory, existsError) || existsError) {
        result.error = "Папка готового пака или staging уже существует либо её нельзя проверить. Существующие результаты не перезаписываются.";
        return false;
    }
    if (!std::filesystem::create_directory(stagingDirectory, existsError) || existsError) {
        result.error = "Не удалось атомарно создать staging-папку: " + existsError.message();
        return false;
    }
    StagingDirectoryGuard stagingGuard{stagingDirectory};
    result.packDirectory = stagingDirectory;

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
        const std::array<const char*, 16> hitNames{
            "kick", "snare", "hat", "clap", "rim", "perc", "bass", "pluck",
            "open_hat", "ride", "crash", "tom", "shaker", "cowbell", "woodblock", "flam"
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

    if (!auditGeneratedPackAudio(result, result.error)) return false;

    result.manifestPath = result.packDirectory / "creative_pack.json";
    if (!writeManifest(settings, parameters, result, result.manifestPath, result.error))
        return false;
    result.files.push_back(result.manifestPath);

    // Publish only a completely generated, repaired, read-back-verified and
    // hashed pack. The final rename stays within the same parent filesystem.
    std::vector<std::filesystem::path> relativeFiles;
    relativeFiles.reserve(result.files.size());
    for (const auto& file : result.files) {
        const auto relative = std::filesystem::relative(file, stagingDirectory, existsError);
        if (existsError || relative.empty() || relative.is_absolute()) {
            result.error = "Не удалось безопасно подготовить файлы для атомарной публикации.";
            return false;
        }
        relativeFiles.push_back(relative);
    }
    std::filesystem::path relativePreview;
    if (!result.previewPath.empty()) {
        relativePreview = std::filesystem::relative(result.previewPath, stagingDirectory, existsError);
        if (existsError || relativePreview.empty() || relativePreview.is_absolute()) {
            result.error = "Не удалось безопасно подготовить preview для атомарной публикации.";
            return false;
        }
    }
    std::vector<std::filesystem::path> relativeRepairedFiles;
    relativeRepairedFiles.reserve(result.audioQuality.automaticallyRepairedFiles.size());
    for (const auto& repairedFile : result.audioQuality.automaticallyRepairedFiles) {
        const auto relative = std::filesystem::relative(repairedFile, stagingDirectory, existsError);
        if (existsError || relative.empty() || relative.is_absolute()) {
            result.error = "Не удалось безопасно подготовить автоматическую repair provenance.";
            return false;
        }
        relativeRepairedFiles.push_back(relative);
    }
    std::vector<std::filesystem::path> relativeRepairRecordFiles;
    relativeRepairRecordFiles.reserve(result.audioQuality.automaticRepairRecords.size());
    for (const auto& repairRecord : result.audioQuality.automaticRepairRecords) {
        const auto relative = std::filesystem::relative(repairRecord.filePath, stagingDirectory, existsError);
        if (existsError || relative.empty() || relative.is_absolute()) {
            result.error = "Не удалось безопасно подготовить пути repair evidence.";
            return false;
        }
        relativeRepairRecordFiles.push_back(relative);
    }

    if (std::filesystem::exists(finalPackDirectory, existsError) || existsError) {
        result.error = "Итоговая папка появилась во время генерации; публикация отменена.";
        return false;
    }
    std::filesystem::rename(stagingDirectory, finalPackDirectory, existsError);
    if (existsError) {
        result.error = "Не удалось атомарно опубликовать готовый пакет: " + existsError.message();
        return false;
    }

    result.packDirectory = finalPackDirectory;
    for (std::size_t index = 0u; index < result.files.size(); ++index)
        result.files[index] = finalPackDirectory / relativeFiles[index];
    result.manifestPath = finalPackDirectory / result.manifestPath.filename();
    for (std::size_t index = 0u; index < relativeRepairedFiles.size(); ++index)
        result.audioQuality.automaticallyRepairedFiles[index] =
            finalPackDirectory / relativeRepairedFiles[index];
    for (std::size_t index = 0u; index < relativeRepairRecordFiles.size(); ++index)
        result.audioQuality.automaticRepairRecords[index].filePath =
            finalPackDirectory / relativeRepairRecordFiles[index];
    if (!relativePreview.empty())
        result.previewPath = finalPackDirectory / relativePreview;
    stagingGuard.committed = true;
    result.success = true;
    return true;
}

} // namespace ventu
