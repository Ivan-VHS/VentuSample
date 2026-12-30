#include "audio_production_ai.hpp"

#include "analysis/signal_analysis_v1.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>
#include <system_error>
#include <utility>
#include <vector>

namespace ventu::ai {
namespace {

constexpr std::uint32_t kCheckpointVersion = 1u;
constexpr std::size_t kWorkspaceDoubles = 64u;
constexpr std::uintmax_t kMaximumCheckpointBytes = 256u * 1024u;
constexpr double kMinimumLearningRate = 0.000001;
constexpr double kMaximumLearningRate = 0.20;

std::uint32_t nextRandom(std::uint32_t& state) noexcept {
    if (state == 0u) state = 0x9E3779B9u;
    state ^= state << 13u;
    state ^= state >> 17u;
    state ^= state << 5u;
    return state;
}

double randomSigned(std::uint32_t& state) noexcept {
    const auto value = nextRandom(state) >> 8u;
    return static_cast<double>(value) * (2.0 / 16777215.0) - 1.0;
}

double normalizeDb(double value) noexcept {
    return std::clamp((value + 80.0) / 80.0, 0.0, 1.0);
}

bool validAudio(const AudioBuffer& audio) noexcept {
    if ((audio.channels != 1 && audio.channels != 2) ||
        audio.sampleRate < 8000 || audio.sampleRate > 192000 ||
        audio.samples.empty() ||
        audio.samples.size() % static_cast<std::size_t>(audio.channels) != 0u) {
        return false;
    }
    const auto frames = audio.frames();
    if (frames == 0u || frames > VENTUSAMPLE_AUDIO_DSP_MAX_FRAMES) return false;
    return std::all_of(audio.samples.begin(), audio.samples.end(),
                       [](float sample) { return std::isfinite(sample); });
}

bool validContext(const Parameters& parameters) noexcept {
    return parameters.bpm >= 20 && parameters.bpm <= 400 &&
           parameters.swingPercent >= 0 && parameters.swingPercent <= 100 &&
           parameters.densityPercent >= 0 && parameters.densityPercent <= 100 &&
           parameters.gritPercent >= 0 && parameters.gritPercent <= 100 &&
           parameters.saturationPercent >= 0 && parameters.saturationPercent <= 100 &&
           parameters.stereoPercent >= 0 && parameters.stereoPercent <= 100 &&
           parameters.livingWarmthPercent >= 0 && parameters.livingWarmthPercent <= 100 &&
           parameters.livingTransientPunchPercent >= 0 &&
           parameters.livingTransientPunchPercent <= 100;
}

int blendPercent(int current, int target, unsigned influence) noexcept {
    const double amount = static_cast<double>(influence) / 100.0;
    const double blended = static_cast<double>(current) +
        (static_cast<double>(target) - static_cast<double>(current)) * amount;
    return std::clamp(static_cast<int>(std::lround(blended)), 0, 100);
}

bool checkpointPathSafe(const std::filesystem::path& path,
                        bool mustExist,
                        std::string& error) {
    if (path.empty() || path.native().size() > 4096u || path.filename().empty()) {
        error = "VAI-E0010: checkpoint path is empty or too long.";
        return false;
    }

    std::error_code ec;
    const auto status = std::filesystem::symlink_status(path, ec);
    if (!ec && std::filesystem::is_symlink(status)) {
        error = "VAI-E0011: symbolic-link checkpoints are not accepted.";
        return false;
    }
    if (ec && ec != std::errc::no_such_file_or_directory) {
        error = "VAI-E0012: checkpoint path could not be inspected.";
        return false;
    }
    if (mustExist) {
        if (ec || !std::filesystem::is_regular_file(status)) {
            error = "VAI-E0013: checkpoint must be an existing regular file.";
            return false;
        }
        const auto bytes = std::filesystem::file_size(path, ec);
        if (ec || bytes == 0u || bytes > kMaximumCheckpointBytes) {
            error = "VAI-E0014: checkpoint size is outside the supported limit.";
            return false;
        }
    } else if (!ec && std::filesystem::exists(status) &&
               !std::filesystem::is_regular_file(status)) {
        error = "VAI-E0015: checkpoint destination must be a regular file.";
        return false;
    } else if (!path.parent_path().empty()) {
        const auto parentStatus = std::filesystem::symlink_status(path.parent_path(), ec);
        if (ec || std::filesystem::is_symlink(parentStatus) ||
            !std::filesystem::is_directory(parentStatus)) {
            error = "VAI-E0014: checkpoint parent must be an existing real directory.";
            return false;
        }
    }
    return true;
}

} // namespace

ProductionAssistant::ProductionAssistant() {
    reset();
}

ProductionAssistant::ProductionAssistant(std::uint32_t seed) {
    reset(seed);
}

void ProductionAssistant::bindModel() noexcept {
    layers_[0] = {
        kFeatureCount, kHiddenNeurons,
        hiddenWeights_.data(), hiddenBiases_.data(),
        PL_NEURO_ACTIVATION_RELU
    };
    layers_[1] = {
        kHiddenNeurons, kRecommendationCount,
        outputWeights_.data(), outputBiases_.data(),
        PL_NEURO_ACTIVATION_SIGMOID
    };

    const std::uint64_t currentGeneration = model_.generation;
    model_ = {
        PL_NEURO_ABI_VERSION,
        PL_NEURO_FRAMEWORK_SOKK,
        kFeatureCount,
        layers_.size(),
        layers_.data(),
        currentGeneration
    };
    ready_ = pl_neuro_contract_default(
        PL_NEURO_FRAMEWORK_SOKK, 0u, &inferenceContract_) == 0 &&
        pl_neuro_model_validate(&model_, &inferenceContract_, nullptr) == 0;
}

void ProductionAssistant::reset(std::uint32_t seed) noexcept {
    seed_ = seed == 0u ? 0xA17D10A1u : seed;
    std::uint32_t randomState = seed_;
    const double hiddenLimit = std::sqrt(
        6.0 / static_cast<double>(kFeatureCount + kHiddenNeurons));
    const double outputLimit = std::sqrt(
        6.0 / static_cast<double>(kHiddenNeurons + kRecommendationCount));

    for (double& weight : hiddenWeights_)
        weight = randomSigned(randomState) * hiddenLimit;
    hiddenBiases_.fill(0.0);
    for (double& weight : outputWeights_)
        weight = randomSigned(randomState) * outputLimit;
    outputBiases_.fill(0.0);

    model_.generation = 0u;
    bindModel();
}

bool ProductionAssistant::extractFeatures(
    const AudioBuffer& audio,
    const Parameters& context,
    ProductionFeatures& output,
    std::string& error) const {
    error.clear();
    if (!ready_) {
        error = "VAI-E0001: neural model is not initialized.";
        return false;
    }
    if (!validAudio(audio)) {
        error = "VAI-E0002: input audio has an unsupported shape or invalid samples.";
        return false;
    }
    if (!validContext(context)) {
        error = "VAI-E0003: generation context is outside supported bounds.";
        return false;
    }
    const std::string contextValidation = validate(context);
    if (!contextValidation.empty()) {
        error = "VAI-E0009: invalid generator context: " + contextValidation;
        return false;
    }

    ventusample_audio_buffer_view_v1 view{};
    view.samples = audio.samples.data();
    view.frames = static_cast<std::uint64_t>(audio.frames());
    view.sample_rate = static_cast<std::uint32_t>(audio.sampleRate);
    view.channels = static_cast<std::uint32_t>(audio.channels);

    ventusample_audio_analysis_v1 signal{};
    if (ventusample_audio_analyze_v1(&view, &signal) != VENTUSAMPLE_AUDIO_DSP_OK) {
        error = "VAI-E0004: native signal analysis rejected the input.";
        return false;
    }

    ProductionFeatures candidate;
    candidate.quality = analyzeSampleQuality(audio);
    if (!candidate.quality.valid) {
        error = "VAI-E0005: sample quality analysis failed: " +
            candidate.quality.message;
        return false;
    }
    candidate.reference = analyzeMusicReference(audio);

    const double lowPower = signal.low_band_rms * signal.low_band_rms;
    const double midPower = signal.mid_band_rms * signal.mid_band_rms;
    const double highPower = signal.high_band_rms * signal.high_band_rms;
    const double totalBandPower = lowPower + midPower + highPower;
    const double inverseBandPower = totalBandPower > 1.0e-18
        ? 1.0 / totalBandPower : 0.0;

    auto& f = candidate.values;
    f[0] = normalizeDb(candidate.quality.samplePeakDbfs);
    f[1] = normalizeDb(candidate.quality.rmsDbfs);
    f[2] = std::clamp(candidate.quality.crestDb / 36.0, 0.0, 1.0);
    f[3] = lowPower * inverseBandPower;
    f[4] = midPower * inverseBandPower;
    f[5] = highPower * inverseBandPower;
    f[6] = signal.stereo_correlation_valid != 0
        ? std::clamp((signal.stereo_correlation + 1.0) * 0.5, 0.0, 1.0)
        : 0.5;
    f[7] = signal.stereo_correlation_valid != 0 ? 1.0 : 0.0;
    const double dc = std::max(std::abs(signal.left_dc_offset),
                               std::abs(signal.right_dc_offset));
    f[8] = std::clamp(dc / 0.01, 0.0, 1.0);

    double bpm = static_cast<double>(context.bpm);
    double swing = static_cast<double>(context.swingPercent);
    if (candidate.reference.valid && candidate.reference.bpmConfidence >= 0.55) {
        const double confidence = std::clamp(candidate.reference.bpmConfidence, 0.0, 0.85);
        bpm = bpm * (1.0 - confidence) +
            static_cast<double>(candidate.reference.estimatedBpm) * confidence;
        if (candidate.reference.swingDetected)
            swing = swing * (1.0 - confidence) +
                static_cast<double>(candidate.reference.estimatedSwingPercent) * confidence;
    }
    f[9] = std::clamp((bpm - 20.0) / 380.0, 0.0, 1.0);
    f[10] = std::clamp(swing / 100.0, 0.0, 1.0);
    f[11] = static_cast<double>(context.densityPercent) / 100.0;
    // Impact proxy from controls available in the generator contract.
    f[12] = std::clamp(
        0.65 * static_cast<double>(context.densityPercent) / 100.0 +
        0.15 * static_cast<double>(context.gritPercent) / 100.0 +
        0.20 * static_cast<double>(context.saturationPercent) / 100.0,
        0.0, 1.0);

    for (const double value : f) {
        if (!std::isfinite(value) || value < 0.0 || value > 1.0) {
            error = "VAI-E0006: feature normalization produced an invalid value.";
            return false;
        }
    }

    output = std::move(candidate);
    return true;
}

ProductionReport ProductionAssistant::recommend(
    const AudioBuffer& audio,
    const Parameters& current) const {
    ProductionReport report;
    ProductionFeatures features;
    std::string error;
    if (!extractFeatures(audio, current, features, error)) {
        report.message = std::move(error);
        return report;
    }

    std::size_t workspaceSize = 0u;
    if (pl_neuro_inference_workspace_size(&model_, &workspaceSize) != 0 ||
        workspaceSize > kWorkspaceDoubles) {
        report.message = "VAI-E0007: neural inference workspace exceeds the local budget.";
        return report;
    }

    std::array<double, kWorkspaceDoubles> workspace{};
    std::array<double, kRecommendationCount> prediction{};
    if (pl_neuro_sokk_infer(
            &model_, &inferenceContract_,
            features.values.data(), features.values.size(),
            prediction.data(), prediction.size(),
            workspace.data(), workspaceSize) != 0) {
        report.message = "VAI-E0008: neural inference rejected the feature vector or model.";
        return report;
    }

    const auto toPercent = [](double value) noexcept {
        if (!std::isfinite(value)) return 50;
        return std::clamp(static_cast<int>(std::lround(
            std::clamp(value, 0.0, 1.0) * 100.0)), 0, 100);
    };

    report.features = std::move(features);
    report.recommendation = {
        toPercent(prediction[0]),
        toPercent(prediction[1]),
        toPercent(prediction[2]),
        toPercent(prediction[3]),
        toPercent(prediction[4]),
        toPercent(prediction[5])
    };
    report.modelGeneration = model_.generation;
    report.valid = true;
    report.message = model_.generation == 0u
        ? "Локальная модель готова; рекомендации нейтральные до обучения на одобренных результатах."
        : "Локальная production-модель выдала адаптивную рекомендацию.";
    return report;
}

AssistedGenerationReport ProductionAssistant::generateAssisted(
    const Parameters& current,
    const AudioBuffer* reference,
    unsigned influencePercent,
    int variation) const {
    AssistedGenerationReport report;
    if (variation < 0 || variation > 65535) {
        report.message = "VAI-E0016: generation variation must be in 0..65535.";
        return report;
    }

    Parameters candidateParameters = current;
    const std::string currentValidation = validate(candidateParameters);
    if (!currentValidation.empty()) {
        report.message = "VAI-E0017: generator rejected the input settings: " +
            currentValidation;
        return report;
    }

    if (reference != nullptr) {
        report.assistant = recommend(*reference, candidateParameters);
        if (!report.assistant.valid) {
            report.message = "VAI-E0018: reference analysis failed: " +
                report.assistant.message;
            return report;
        }
        std::string error;
        if (!applyRecommendation(report.assistant.recommendation,
                                 influencePercent, candidateParameters, error)) {
            report.message = "VAI-E0019: AI recommendation was not applied: " + error;
            return report;
        }
    } else if (influencePercent != 0u) {
        report.message = "VAI-E0028: AI influence requires a reference audio buffer.";
        return report;
    }

    AudioBuffer generated = render(
        candidateParameters, variation, std::string{}, reference);
    if (!validAudio(generated)) {
        report.message = "VAI-E0029: generator returned an invalid audio buffer.";
        return report;
    }

    SampleQualityReport quality = analyzeSampleQuality(generated);
    if (!quality.valid) {
        report.message = "VAI-E0034: generated audio failed quality analysis: " +
            quality.message;
        return report;
    }

    const CadenceStats cadence = analyzeCadence(
        generated, candidateParameters.bpm, candidateParameters.swingPercent);

    report.parameters = std::move(candidateParameters);
    report.audio = std::move(generated);
    report.quality = std::move(quality);
    report.cadence = cadence;
    report.valid = true;
    report.message = reference != nullptr
        ? "AI-assisted generation completed; technical and cadence evidence attached."
        : "Generation completed with the supplied settings; no reference model was applied.";
    return report;
}

bool ProductionAssistant::learnFromAcceptedResult(
    const AudioBuffer& audio,
    const Parameters& before,
    const Parameters& accepted,
    double learningRate,
    double* loss,
    std::string& error) {
    error.clear();
    if (!ready_) {
        error = "VAI-E0020: neural model is not initialized.";
        return false;
    }
    if (loss == nullptr || !std::isfinite(learningRate) ||
        learningRate < kMinimumLearningRate || learningRate > kMaximumLearningRate) {
        error = "VAI-E0021: learning rate must be finite and between 0.000001 and 0.20.";
        return false;
    }
    if (!validContext(accepted)) {
        error = "VAI-E0022: accepted generation settings are outside supported bounds.";
        return false;
    }
    const std::string acceptedValidation = validate(accepted);
    if (!acceptedValidation.empty()) {
        error = "VAI-E0027: accepted generation settings failed validation: " +
            acceptedValidation;
        return false;
    }

    const pl_neuro_privacy_policy localOnly{
        PL_NEURO_ABI_VERSION, 0u, 0u, 0u, 0u, 0u
    };
    if (pl_neuro_ghostery_validate_privacy(&localOnly) != 0) {
        error = "VAI-E0023: local-only privacy admission failed.";
        return false;
    }

    ProductionFeatures features;
    if (!extractFeatures(audio, before, features, error)) return false;

    std::array<double, kRecommendationCount> target{{
        static_cast<double>(accepted.densityPercent) / 100.0,
        static_cast<double>(accepted.gritPercent) / 100.0,
        static_cast<double>(accepted.saturationPercent) / 100.0,
        static_cast<double>(accepted.stereoPercent) / 100.0,
        static_cast<double>(accepted.livingWarmthPercent) / 100.0,
        static_cast<double>(accepted.livingTransientPunchPercent) / 100.0
    }};

    pl_neuro_model trainingModel = model_;
    trainingModel.framework = PL_NEURO_FRAMEWORK_JUMPJU;
    pl_neuro_contract trainingContract{};
    if (pl_neuro_contract_default(
            PL_NEURO_FRAMEWORK_JUMPJU,
            PL_NEURO_CONTRACT_ALLOW_TRAINING,
            &trainingContract) != 0) {
        error = "VAI-E0024: could not create the bounded local training contract.";
        return false;
    }

    std::size_t workspaceSize = 0u;
    if (pl_neuro_training_workspace_size(&trainingModel, &workspaceSize) != 0 ||
        workspaceSize > kWorkspaceDoubles) {
        error = "VAI-E0025: neural training workspace exceeds the local budget.";
        return false;
    }

    std::array<double, kWorkspaceDoubles> workspace{};
    double candidateLoss = 0.0;
    if (pl_neuro_jumpju_train_step(
            &trainingModel, &trainingContract,
            features.values.data(), features.values.size(),
            target.data(), target.size(),
            learningRate, workspace.data(), workspaceSize,
            &candidateLoss) != 0) {
        error = "VAI-E0026: bounded neural training step was rejected.";
        return false;
    }

    model_.generation = trainingModel.generation;
    *loss = candidateLoss;
    return true;
}

bool ProductionAssistant::applyRecommendation(
    const ProductionRecommendation& recommendation,
    unsigned influencePercent,
    Parameters& parameters,
    std::string& error) const {
    error.clear();
    if (influencePercent > 100u) {
        error = "VAI-E0030: recommendation influence must be in 0..100.";
        return false;
    }
    const std::array<int, kRecommendationCount> values{{
        recommendation.densityPercent,
        recommendation.gritPercent,
        recommendation.saturationPercent,
        recommendation.stereoPercent,
        recommendation.warmthPercent,
        recommendation.transientPunchPercent
    }};
    if (std::any_of(values.begin(), values.end(),
                    [](int value) { return value < 0 || value > 100; })) {
        error = "VAI-E0031: recommendation values must be in 0..100.";
        return false;
    }
    if (!validContext(parameters)) {
        error = "VAI-E0032: current generation settings are outside supported bounds.";
        return false;
    }

    Parameters candidate = parameters;
    candidate.densityPercent = blendPercent(
        candidate.densityPercent, recommendation.densityPercent, influencePercent);
    candidate.gritPercent = blendPercent(
        candidate.gritPercent, recommendation.gritPercent, influencePercent);
    candidate.saturationPercent = blendPercent(
        candidate.saturationPercent, recommendation.saturationPercent, influencePercent);
    candidate.stereoPercent = blendPercent(
        candidate.stereoPercent, recommendation.stereoPercent, influencePercent);
    candidate.livingWarmthPercent = blendPercent(
        candidate.livingWarmthPercent, recommendation.warmthPercent, influencePercent);
    candidate.livingTransientPunchPercent = blendPercent(
        candidate.livingTransientPunchPercent,
        recommendation.transientPunchPercent, influencePercent);

    const std::string validation = validate(candidate);
    if (!validation.empty()) {
        error = "VAI-E0033: generator rejected the proposed settings: " + validation;
        return false;
    }
    parameters = std::move(candidate);
    return true;
}

bool ProductionAssistant::saveCheckpoint(
    const std::filesystem::path& path,
    std::string& error) const {
    error.clear();
    if (!ready_) {
        error = "VAI-E0040: neural model is not initialized.";
        return false;
    }
    if (!checkpointPathSafe(path, false, error)) return false;

    std::filesystem::path temporary = path;
    temporary += ".tmp";
    std::error_code ec;
    const auto temporaryStatus = std::filesystem::symlink_status(temporary, ec);
    if (!ec && std::filesystem::is_symlink(temporaryStatus)) {
        error = "VAI-E0041: temporary checkpoint path is a symbolic link.";
        return false;
    }

    {
        std::ofstream stream(temporary, std::ios::binary | std::ios::trunc);
        if (!stream) {
            error = "VAI-E0042: could not open temporary checkpoint for writing.";
            return false;
        }
        stream.imbue(std::locale::classic());
        stream << "VENTUSAMPLE_AUDIO_AI_MODEL\n"
               << kCheckpointVersion << ' '
               << kFeatureCount << ' '
               << kHiddenNeurons << ' '
               << kRecommendationCount << '\n'
               << seed_ << ' ' << model_.generation << '\n'
               << std::setprecision(17);
        for (const double value : hiddenWeights_) stream << value << '\n';
        for (const double value : hiddenBiases_) stream << value << '\n';
        for (const double value : outputWeights_) stream << value << '\n';
        for (const double value : outputBiases_) stream << value << '\n';
        stream.flush();
        if (!stream) {
            stream.close();
            std::filesystem::remove(temporary, ec);
            error = "VAI-E0043: checkpoint write did not complete.";
            return false;
        }
    }

    // A two-step backup/replace keeps the previous checkpoint recoverable on
    // platforms where filesystem::rename cannot replace an existing file.
    std::filesystem::path backup = path;
    backup += ".bak";
    const auto backupStatus = std::filesystem::symlink_status(backup, ec);
    if (!ec && std::filesystem::exists(backupStatus)) {
        std::error_code ignored;
        std::filesystem::remove(temporary, ignored);
        error = "VAI-E0044: backup path already exists; recover or remove it before saving.";
        return false;
    }
    if (ec && ec != std::errc::no_such_file_or_directory) {
        std::error_code ignored;
        std::filesystem::remove(temporary, ignored);
        error = "VAI-E0045: backup path could not be inspected.";
        return false;
    }

    bool backedUp = false;
    if (std::filesystem::exists(path)) {
        std::filesystem::rename(path, backup, ec);
        if (ec) {
            std::error_code ignored;
            std::filesystem::remove(temporary, ignored);
            error = "VAI-E0046: existing checkpoint could not be moved to its recovery file.";
            return false;
        }
        backedUp = true;
    }

    std::filesystem::rename(temporary, path, ec);
    if (ec) {
        if (backedUp) {
            std::error_code restoreError;
            std::filesystem::rename(backup, path, restoreError);
        }
        std::error_code ignored;
        std::filesystem::remove(temporary, ignored);
        error = "VAI-E0047: checkpoint replacement failed: " + ec.message();
        return false;
    }

    if (backedUp) {
        std::error_code ignored;
        std::filesystem::remove(backup, ignored);
    }
    return true;
}

bool ProductionAssistant::loadCheckpoint(
    const std::filesystem::path& path,
    std::string& error) {
    error.clear();
    if (!checkpointPathSafe(path, true, error)) return false;

    std::ifstream stream(path, std::ios::binary);
    if (!stream) {
        error = "VAI-E0050: could not open checkpoint.";
        return false;
    }
    stream.imbue(std::locale::classic());

    std::string magic;
    std::uint32_t version = 0u;
    std::size_t inputCount = 0u, hiddenCount = 0u, outputCount = 0u;
    std::uint32_t loadedSeed = 0u;
    std::uint64_t loadedGeneration = 0u;
    if (!(stream >> magic >> version >> inputCount >> hiddenCount >> outputCount
                 >> loadedSeed >> loadedGeneration) ||
        magic != "VENTUSAMPLE_AUDIO_AI_MODEL" ||
        version != kCheckpointVersion ||
        inputCount != kFeatureCount ||
        hiddenCount != kHiddenNeurons ||
        outputCount != kRecommendationCount ||
        loadedSeed == 0u) {
        error = "VAI-E0051: checkpoint header or topology is invalid.";
        return false;
    }

    auto readWeights = [&stream](auto& values) {
        for (double& value : values) {
            if (!(stream >> value) || !std::isfinite(value) ||
                std::abs(value) > 1.0e6) return false;
        }
        return true;
    };

    auto hiddenWeights = hiddenWeights_;
    auto hiddenBiases = hiddenBiases_;
    auto outputWeights = outputWeights_;
    auto outputBiases = outputBiases_;
    if (!readWeights(hiddenWeights) || !readWeights(hiddenBiases) ||
        !readWeights(outputWeights) || !readWeights(outputBiases)) {
        error = "VAI-E0052: checkpoint contains missing or invalid weights.";
        return false;
    }
    stream >> std::ws;
    if (!stream.eof()) {
        error = "VAI-E0053: checkpoint contains unexpected trailing data.";
        return false;
    }

    hiddenWeights_ = hiddenWeights;
    hiddenBiases_ = hiddenBiases;
    outputWeights_ = outputWeights;
    outputBiases_ = outputBiases;
    seed_ = loadedSeed;
    model_.generation = loadedGeneration;
    bindModel();
    if (!ready_) {
        error = "VAI-E0054: loaded neural topology failed validation.";
        return false;
    }
    return true;
}

} // namespace ventu::ai
