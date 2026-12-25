#pragma once

#include "generator.hpp"
#include "sample_quality.hpp"
#include "music_reference.hpp"
#include "pytyliki_neuro_suite.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>

namespace ventu::ai {

inline constexpr std::size_t kFeatureCount = 13u;
inline constexpr std::size_t kHiddenNeurons = 16u;
inline constexpr std::size_t kRecommendationCount = 6u;

struct ProductionFeatures final {
    std::array<double, kFeatureCount> values{};
    SampleQualityReport quality;
    MusicReferenceProfile reference;
};

struct ProductionRecommendation final {
    int densityPercent{64};
    int gritPercent{22};
    int saturationPercent{24};
    int stereoPercent{72};
    int warmthPercent{35};
    int transientPunchPercent{25};
};

struct ProductionReport final {
    bool valid{false};
    std::string message;
    ProductionFeatures features;
    ProductionRecommendation recommendation;
    std::uint64_t modelGeneration{0u};
};

struct AssistedGenerationReport final {
    bool valid{false};
    std::string message;
    Parameters parameters;
    ProductionReport assistant;
    AudioBuffer audio;
    SampleQualityReport quality;
    CadenceStats cadence;
};

class ProductionAssistant final {
public:
    ProductionAssistant();
    explicit ProductionAssistant(std::uint32_t seed);

    ProductionAssistant(const ProductionAssistant&) = delete;
    ProductionAssistant& operator=(const ProductionAssistant&) = delete;

    // Deterministic local initialization. The model starts neutral and learns
    // only from explicit producer-approved before/after parameter pairs.
    void reset(std::uint32_t seed = 0xA17D10A1u) noexcept;

    [[nodiscard]] bool ready() const noexcept { return ready_; }
    [[nodiscard]] std::uint64_t generation() const noexcept { return model_.generation; }

    // Analysis and inference are worker-thread operations, never audio callbacks.
    [[nodiscard]] ProductionReport recommend(
        const AudioBuffer& audio, const Parameters& current) const;

    // Optional-reference generation: analyse the reference, apply the model's
    // recommendation at the requested influence, render with the canonical
    // generator and attach quality/cadence evidence to the result.
    [[nodiscard]] AssistedGenerationReport generateAssisted(
        const Parameters& current,
        const AudioBuffer* reference = nullptr,
        unsigned influencePercent = 50u,
        int variation = 0) const;

    // Call only after the producer accepts a result. "before" is the context
    // used for inference; "accepted" contains the final chosen generation
    // controls. Raw audio and feature vectors are never persisted.
    [[nodiscard]] bool learnFromAcceptedResult(
        const AudioBuffer& audio,
        const Parameters& before,
        const Parameters& accepted,
        double learningRate,
        double* loss,
        std::string& error);

    // Blend a recommendation into a copy of Parameters and commit only if the
    // generator's own validation accepts the complete result.
    [[nodiscard]] bool applyRecommendation(
        const ProductionRecommendation& recommendation,
        unsigned influencePercent,
        Parameters& parameters,
        std::string& error) const;

    // Checkpoints contain only model metadata and numeric weights/biases.
    // Writes are explicit, local, bounded and transactional.
    [[nodiscard]] bool saveCheckpoint(
        const std::filesystem::path& path, std::string& error) const;
    [[nodiscard]] bool loadCheckpoint(
        const std::filesystem::path& path, std::string& error);

private:
    [[nodiscard]] bool extractFeatures(
        const AudioBuffer& audio,
        const Parameters& context,
        ProductionFeatures& output,
        std::string& error) const;

    void bindModel() noexcept;

    std::array<double, kFeatureCount * kHiddenNeurons> hiddenWeights_{};
    std::array<double, kHiddenNeurons> hiddenBiases_{};
    std::array<double, kHiddenNeurons * kRecommendationCount> outputWeights_{};
    std::array<double, kRecommendationCount> outputBiases_{};
    std::array<pl_neuro_layer, 2u> layers_{};
    pl_neuro_model model_{};
    pl_neuro_contract inferenceContract_{};
    std::uint32_t seed_{0xA17D10A1u};
    bool ready_{false};
};

} // namespace ventu::ai
