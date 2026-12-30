#include "ai/audio_production_ai.hpp"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <array>
#include <cassert>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <string>

namespace {

ventu::AudioBuffer makeReference() {
    ventu::AudioBuffer audio;
    audio.sampleRate = 44100;
    audio.channels = 2;
    constexpr std::size_t frames = 44100u;
    audio.samples.resize(frames * 2u);
    for (std::size_t frame = 0u; frame < frames; ++frame) {
        const double time = static_cast<double>(frame) / 44100.0;
        const double kick = std::sin(2.0 * 3.14159265358979323846 * 55.0 * time);
        const double body = std::sin(2.0 * 3.14159265358979323846 * 220.0 * time);
        const double air = std::sin(2.0 * 3.14159265358979323846 * 4400.0 * time);
        const double left = 0.34 * kick + 0.17 * body + 0.035 * air;
        const double right = 0.33 * kick + 0.17 * body + 0.045 * air;
        audio.samples[frame * 2u] = static_cast<float>(left);
        audio.samples[frame * 2u + 1u] = static_cast<float>(right);
    }
    return audio;
}

bool sameRecommendation(const ventu::ai::ProductionRecommendation& left,
                        const ventu::ai::ProductionRecommendation& right) {
    return left.densityPercent == right.densityPercent &&
           left.gritPercent == right.gritPercent &&
           left.saturationPercent == right.saturationPercent &&
           left.stereoPercent == right.stereoPercent &&
           left.warmthPercent == right.warmthPercent &&
           left.transientPunchPercent == right.transientPunchPercent;
}

} // namespace

int main() {
    using namespace ventu;
    using namespace ventu::ai;

    const AudioBuffer audio = makeReference();
    Parameters before;
    before.bpm = 93;
    before.swingPercent = 58;
    before.densityPercent = 64;
    before.gritPercent = 22;
    before.saturationPercent = 24;
    before.stereoPercent = 72;

    ProductionAssistant assistant(0x12345678u);
    ProductionAssistant sameSeed(0x12345678u);
    assert(assistant.ready());
    assert(assistant.generation() == 0u);

    const auto first = assistant.recommend(audio, before);
    const auto repeat = sameSeed.recommend(audio, before);
    assert(first.valid);
    assert(repeat.valid);
    assert(first.features.quality.valid);
    assert(first.features.values.size() == kFeatureCount);
    assert(first.modelGeneration == 0u);
    assert(sameRecommendation(first.recommendation, repeat.recommendation));
    assert(first.recommendation.densityPercent >= 0 &&
           first.recommendation.densityPercent <= 100);
    assert(first.recommendation.stereoPercent >= 0 &&
           first.recommendation.stereoPercent <= 100);

    Parameters applied = before;
    std::string error;
    const ProductionRecommendation chosen{80, 25, 30, 55, 65, 48};
    assert(assistant.applyRecommendation(chosen, 50u, applied, error));
    assert(error.empty());
    assert(applied.densityPercent == 72);
    assert(applied.gritPercent == 24);
    assert(applied.saturationPercent == 27);
    assert(applied.stereoPercent == 64);
    assert(applied.livingWarmthPercent == 50);
    assert(applied.livingTransientPunchPercent == 37);

    Parameters unchanged = before;
    assert(assistant.applyRecommendation(chosen, 0u, unchanged, error));
    assert(unchanged.densityPercent == before.densityPercent);
    assert(unchanged.gritPercent == before.gritPercent);

    const auto generationBeforeLearning = assistant.generation();
    Parameters accepted = before;
    accepted.densityPercent = 86;
    accepted.gritPercent = 34;
    accepted.saturationPercent = 41;
    accepted.stereoPercent = 58;
    accepted.livingWarmthPercent = 73;
    accepted.livingTransientPunchPercent = 61;
    double loss = -1.0;
    assert(assistant.learnFromAcceptedResult(
        audio, before, accepted, 0.035, &loss, error));
    assert(error.empty());
    assert(std::isfinite(loss));
    assert(loss >= 0.0);
    assert(assistant.generation() == generationBeforeLearning + 1u);

    const auto afterLearning = assistant.recommend(audio, before);
    assert(afterLearning.valid);
    assert(afterLearning.modelGeneration == assistant.generation());

    const auto assisted = assistant.generateAssisted(before, &audio, 35u, 2);
    assert(assisted.valid);
    assert(assisted.assistant.valid);
    assert(assisted.quality.valid);
    assert(!assisted.audio.samples.empty());
    assert(assisted.parameters.densityPercent >= 0 &&
           assisted.parameters.densityPercent <= 100);

    const auto checkpoint = std::filesystem::temp_directory_path() /
        "ventusample-audio-production-ai-test.vai";
    std::error_code ec;
    std::filesystem::remove(checkpoint, ec);
    std::filesystem::remove(checkpoint.string() + ".tmp", ec);

    assert(assistant.saveCheckpoint(checkpoint, error));
    assert(error.empty());
    ProductionAssistant restored(0xCAFEBABEu);
    assert(restored.loadCheckpoint(checkpoint, error));
    assert(error.empty());
    assert(restored.generation() == assistant.generation());
    const auto restoredReport = restored.recommend(audio, before);
    assert(restoredReport.valid);
    assert(sameRecommendation(afterLearning.recommendation,
                              restoredReport.recommendation));
    assert(restored.saveCheckpoint(checkpoint, error));
    assert(error.empty());

    const auto generationBeforeRejectedLearning = restored.generation();
    assert(!restored.learnFromAcceptedResult(
        audio, before, accepted, std::nan(""), &loss, error));
    assert(!error.empty());
    assert(restored.generation() == generationBeforeRejectedLearning);

    {
        std::ofstream corrupt(checkpoint, std::ios::binary | std::ios::trunc);
        assert(corrupt);
        corrupt << "not a Ventu AI checkpoint\n";
    }
    assert(!restored.loadCheckpoint(checkpoint, error));
    assert(!error.empty());
    assert(restored.generation() == generationBeforeRejectedLearning);

    std::filesystem::remove(checkpoint, ec);
    std::filesystem::remove(checkpoint.string() + ".tmp", ec);
    return 0;
}
