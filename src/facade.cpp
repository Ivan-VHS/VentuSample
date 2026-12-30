#include "facade.hpp"

#include <utility>

namespace ventu {

FacadeResponse execute(const FacadeRequest& request) {
    FacadeResponse response;
    std::string error;

    switch (request.operation) {
    case FacadeOperation::ValidateParameters:
        if (request.parameters == nullptr) {
            response.message = "parameters are required";
            return response;
        }
        response.message = validate(*request.parameters);
        response.success = response.message.empty();
        return response;

    case FacadeOperation::LoadWave:
        if (request.path.empty()) {
            response.message = "wave path is required";
            return response;
        }
        response.audio = loadWave(request.path, response.message);
        response.success = response.message.empty() && !response.audio.samples.empty();
        return response;

    case FacadeOperation::Render:
        if (request.parameters == nullptr) {
            response.message = "generation parameters are required";
            return response;
        }
        response.message = validate(*request.parameters);
        if (!response.message.empty()) return response;
        response.audio = render(
            *request.parameters, request.variation, request.oneShot,
            request.sourceSample);
        response.success = !response.audio.samples.empty();
        if (!response.success) response.message = "render produced no audio frames";
        return response;

    case FacadeOperation::AnalyzeCadence:
        if (request.audio == nullptr) {
            response.message = "audio buffer is required";
            return response;
        }
        response.cadence = analyzeCadence(
            *request.audio, request.bpm, request.swingPercent, request.toleranceMs);
        response.success = response.cadence.valid;
        response.message = response.cadence.error;
        return response;

    case FacadeOperation::MeasureAudio:
        if (request.audio == nullptr) {
            response.message = "audio buffer is required";
            return response;
        }
        response.audioStats = measure(*request.audio);
        response.success = true;
        return response;

    case FacadeOperation::WriteWave:
        if (request.audio == nullptr || request.path.empty()) {
            response.message = "audio buffer and output path are required";
            return response;
        }
        response.success = writeWave(
            request.path, *request.audio, response.message,
            request.waveOptions, &response.waveMetadata);
        if (request.waveMetadata != nullptr) {
            *request.waveMetadata = response.waveMetadata;
        }
        return response;

    case FacadeOperation::WriteMidi:
        if (request.audio == nullptr || request.path.empty()) {
            response.message = "audio buffer and MIDI output path are required";
            return response;
        }
        response.success = writeMidi(
            request.path, *request.audio, request.bpm, response.message);
        return response;

    case FacadeOperation::GeneratePack:
        if (request.parameters == nullptr || request.outputDirectory.empty()) {
            response.message = "generation parameters and output directory are required";
            return response;
        }
        response.message = validate(*request.parameters);
        if (!response.message.empty()) return response;
        if (request.masteringOptions != nullptr) {
            response.batch = generatePack(
                *request.parameters, request.outputDirectory, request.sourceSample,
                *request.masteringOptions, request.cancelRequested, request.progress);
        } else {
            response.batch = generatePack(
                *request.parameters, request.outputDirectory,
                request.cancelRequested, request.progress);
        }
        response.success = static_cast<bool>(response.batch);
        response.message = response.batch.error;
        return response;

    case FacadeOperation::RenderToWave: {
        if (request.pipelineRenderRequest == nullptr || request.feedbackBus == nullptr) {
            response.message = "pipeline render request and feedback bus are required";
            return response;
        }
        pipeline::Unifier unifier(*request.feedbackBus, request.renderTelemetry);
        pipeline::Diagnostic diagnostic;
        response.commitReceipt = unifier.renderToWave(*request.pipelineRenderRequest, diagnostic);
        response.success = response.commitReceipt->committed;
        response.message = diagnostic.message;
        return response;
    }

    case FacadeOperation::ValidateProject:
        if (request.project == nullptr) {
            response.message = "DAW project is required";
            return response;
        }
        response.projectValidation = daw::validateProject(*request.project);
        response.success = response.projectValidation.valid();
        if (!response.success && !response.projectValidation.errors.empty()) {
            response.message = response.projectValidation.errors.front();
        }
        return response;

    case FacadeOperation::AddTrack:
        if (request.project == nullptr) {
            response.message = "DAW project is required";
            return response;
        }
        response.success = daw::addTrack(*request.project, request.track, &response.message);
        return response;

    case FacadeOperation::AddTake:
        if (request.project == nullptr || request.clipId.empty()) {
            response.message = "DAW project and clip identifier are required";
            return response;
        }
        response.success = daw::addTake(
            *request.project, request.trackId, request.clipId,
            request.take, request.makeActive, &response.message);
        return response;

    case FacadeOperation::SelectTake:
        if (request.project == nullptr || request.clipId.empty()) {
            response.message = "DAW project and clip identifier are required";
            return response;
        }
        response.success = daw::selectTake(
            *request.project, request.trackId, request.clipId,
            request.takeIndex, &response.message);
        return response;

    case FacadeOperation::SetCompRegion:
        if (request.project == nullptr || request.clipId.empty()) {
            response.message = "DAW project and clip identifier are required";
            return response;
        }
        response.success = daw::setCompRegion(
            *request.project, request.trackId, request.clipId,
            request.startFrame, request.endFrame, request.takeIndex,
            &response.message);
        return response;

    case FacadeOperation::ClearCompRegions:
        if (request.project == nullptr || request.clipId.empty()) {
            response.message = "DAW project and clip identifier are required";
            return response;
        }
        response.success = daw::clearCompRegions(
            *request.project, request.trackId, request.clipId, &response.message);
        return response;

    case FacadeOperation::PrepareAudioEngine:
        if (request.engine == nullptr || request.project == nullptr) {
            response.message = "audio engine and DAW project are required";
            return response;
        }
        response.success = request.engine->prepare(
            *request.project, request.maxBlockFrames, &response.message);
        return response;

    case FacadeOperation::ReleaseAudioEngine:
        if (request.engine == nullptr) {
            response.message = "audio engine is required";
            return response;
        }
        request.engine->release();
        response.success = true;
        return response;

    case FacadeOperation::StartAudioEngine:
        if (request.engine == nullptr) {
            response.message = "audio engine is required";
            return response;
        }
        response.success = request.engine->start();
        if (!response.success) response.message = "audio engine is not prepared";
        return response;

    case FacadeOperation::StopAudioEngine:
        if (request.engine == nullptr) {
            response.message = "audio engine is required";
            return response;
        }
        request.engine->stop();
        response.success = true;
        return response;

    case FacadeOperation::SeekAudioEngine:
        if (request.engine == nullptr) {
            response.message = "audio engine is required";
            return response;
        }
        response.success = request.engine->seek(request.frame);
        if (!response.success) response.message = "audio engine seek was rejected";
        response.positionFrames = request.engine->positionFrames();
        return response;

    case FacadeOperation::SetMasterGain:
        if (request.engine == nullptr) {
            response.message = "audio engine is required";
            return response;
        }
        response.success = request.engine->setMasterGainDb(request.gainDb);
        if (!response.success) response.message = "master gain is outside the supported range";
        return response;

    case FacadeOperation::RenderAudioBlock:
        if (request.engine == nullptr || request.output == nullptr) {
            response.message = "audio engine and output buffer are required";
            return response;
        }
        response.success = request.engine->renderBlock(request.output, request.frames);
        response.positionFrames = request.engine->positionFrames();
        if (!response.success) response.message = "audio block render was rejected";
        return response;

    case FacadeOperation::BeginRecording:
        if (request.engine == nullptr) {
            response.message = "audio engine is required";
            return response;
        }
        response.success = request.engine->beginRecording(
            request.trackId, request.recordingCapacityFrames, &response.message);
        return response;

    case FacadeOperation::CaptureInput:
        if (request.engine == nullptr || request.input == nullptr) {
            response.message = "audio engine and input buffer are required";
            return response;
        }
        response.acceptedFrames = request.engine->captureInput(
            request.input, request.inputFrames, request.inputChannels);
        response.recordingOverflowed = request.engine->recordingOverflowed();
        response.success = response.acceptedFrames == request.inputFrames &&
                            !response.recordingOverflowed;
        if (!response.success) {
            response.message = response.recordingOverflowed
                ? "recording input capacity exhausted"
                : "audio engine did not accept the full input block";
        }
        return response;

    case FacadeOperation::FinishRecording:
        if (request.engine == nullptr) {
            response.message = "audio engine is required";
            return response;
        }
        response.recording = request.engine->finishRecording(
            request.takeId, request.takeName, &response.message);
        response.success = response.recording.has_value();
        return response;

    case FacadeOperation::CancelRecording:
        if (request.engine == nullptr) {
            response.message = "audio engine is required";
            return response;
        }
        request.engine->cancelRecording();
        response.success = true;
        return response;

    case FacadeOperation::ReadEngineMeters:
        if (request.engine == nullptr) {
            response.message = "audio engine is required";
            return response;
        }
        response.masterMeter = request.engine->masterMeter();
        response.trackMeter = request.engine->trackMeter(request.trackId);
        response.positionFrames = request.engine->positionFrames();
        response.playing = request.engine->isPlaying();
        response.recordingOverflowed = request.engine->recordingOverflowed();
        response.trackInsertLatencyFrames = request.engine->trackInsertLatencyFrames(request.trackId);
        response.trackInsertTailFrames = request.engine->trackInsertTailFrames(request.trackId);
        response.masterInsertLatencyFrames = request.engine->masterInsertLatencyFrames();
        response.masterInsertTailFrames = request.engine->masterInsertTailFrames();
        response.success = true;
        return response;
    }

    response.message = "unsupported VentuSample facade operation";
    return response;
}

} // namespace ventu
