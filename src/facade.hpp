#pragma once

#include "daw_engine.hpp"
#include "generator.hpp"
#include "mastering.hpp"
#include "pipeline_unifier.hpp"

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>

namespace ventu {

enum class FacadeOperation : std::uint8_t {
    ValidateParameters,
    LoadWave,
    Render,
    RenderToWave,
    AnalyzeCadence,
    MeasureAudio,
    WriteWave,
    WriteMidi,
    GeneratePack,
    ValidateProject,
    AddTrack,
    AddTake,
    SelectTake,
    SetCompRegion,
    ClearCompRegions,
    PrepareAudioEngine,
    ReleaseAudioEngine,
    StartAudioEngine,
    StopAudioEngine,
    SeekAudioEngine,
    SetMasterGain,
    RenderAudioBlock,
    BeginRecording,
    CaptureInput,
    FinishRecording,
    CancelRecording,
    ReadEngineMeters
};

/* One typed request carries all optional inputs for one operation. */
struct FacadeRequest final {
    FacadeOperation operation{FacadeOperation::ValidateParameters};

    const Parameters* parameters{nullptr};
    int variation{0};
    std::string oneShot;
    const AudioBuffer* sourceSample{nullptr};
    const AudioBuffer* audio{nullptr};
    std::filesystem::path path;
    std::filesystem::path outputDirectory;
    WavExportOptions waveOptions{};
    WavExportMetadata* waveMetadata{nullptr};
    const MasteringOptions* masteringOptions{nullptr};
    const std::atomic_bool* cancelRequested{nullptr};
    ProgressCallback progress{};
    const pipeline::RenderRequest* pipelineRenderRequest{nullptr};
    pipeline::FeedbackBus* feedbackBus{nullptr};
    diagnostics::RenderTelemetry* renderTelemetry{nullptr};

    int bpm{120};
    int swingPercent{50};
    double toleranceMs{3.0};

    daw::Project* project{nullptr};
    daw::Track track{};
    daw::TrackId trackId{0u};
    std::string clipId;
    daw::Take take{};
    bool makeActive{true};
    std::size_t takeIndex{0u};
    std::size_t startFrame{0u};
    std::size_t endFrame{0u};

    daw::AudioEngine* engine{nullptr};
    std::size_t maxBlockFrames{0u};
    std::uint64_t frame{0u};
    float gainDb{0.0f};
    float* output{nullptr};
    std::size_t frames{0u};

    std::size_t recordingCapacityFrames{0u};
    std::string takeId;
    std::string takeName;
    const float* input{nullptr};
    std::size_t inputFrames{0u};
    unsigned inputChannels{0u};
};

/* All command results are normalized into this response envelope. */
struct FacadeResponse final {
    bool success{false};
    std::string message;
    AudioBuffer audio;
    AudioStats audioStats{};
    CadenceStats cadence{};
    WavExportMetadata waveMetadata{};
    BatchResult batch{};
    std::optional<pipeline::CommitReceipt> commitReceipt;
    daw::ValidationReport projectValidation{};
    std::optional<daw::RecordingResult> recording;
    daw::Meter masterMeter{};
    daw::Meter trackMeter{};
    std::size_t acceptedFrames{0u};
    std::uint64_t positionFrames{0u};
    bool playing{false};
    bool recordingOverflowed{false};
    std::size_t trackInsertLatencyFrames{0u};
    std::size_t trackInsertTailFrames{0u};
    std::size_t masterInsertLatencyFrames{0u};
    std::size_t masterInsertTailFrames{0u};
};

/* The single public entry point for generation, export, editing and transport. */
FacadeResponse execute(const FacadeRequest& request);

} // namespace ventu
