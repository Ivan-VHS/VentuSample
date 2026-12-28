#include "facade.hpp"

#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

namespace {
void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

void testSingleFacadeGenerationAndMeasurement() {
    ventu::Parameters parameters;
    parameters.bars = 1;
    parameters.variations = 1;
    ventu::FacadeRequest request;
    request.operation = ventu::FacadeOperation::ValidateParameters;
    request.parameters = &parameters;
    auto validation = ventu::execute(request);
    require(validation.success, "generator validation should pass through facade");

    request.operation = ventu::FacadeOperation::Render;
    request.variation = 0;
    auto rendered = ventu::execute(request);
    require(rendered.success && !rendered.audio.samples.empty(),
            "offline generation should pass through facade");

    request.operation = ventu::FacadeOperation::MeasureAudio;
    request.audio = &rendered.audio;
    auto measured = ventu::execute(request);
    require(measured.success, "audio measurement should pass through facade");

    request.operation = ventu::FacadeOperation::AnalyzeCadence;
    request.bpm = parameters.bpm;
    request.swingPercent = parameters.swingPercent;
    auto cadence = ventu::execute(request);
    require(cadence.cadence.valid, "cadence analysis should return a valid contract through facade");
}

void testSingleFacadeDAWCommands() {
    using namespace ventu::daw;
    auto asset = std::make_shared<AudioAsset>();
    asset->id = "facade-audio";
    asset->sampleRate = 48000u;
    asset->channels = 2u;
    asset->samples.assign(512u, 0.25f);

    Project project;
    project.name = "Facade project";
    Track track;
    track.id = 1u;
    track.name = "Audio";
    Clip clip;
    clip.id = "clip-a";
    clip.lengthFrames = 256u;
    clip.takes.push_back({"take-a", "Take A", asset, 0u, 256u});
    track.clips.push_back(clip);

    ventu::FacadeRequest request;
    request.operation = FacadeOperation::AddTrack;
    request.project = &project;
    request.track = track;
    auto added = ventu::execute(request);
    require(added.success, "track edit should pass through facade");

    request.operation = FacadeOperation::ValidateProject;
    auto validation = ventu::execute(request);
    require(validation.success, "project validation should pass through facade");

    AudioEngine engine;
    request.operation = FacadeOperation::PrepareAudioEngine;
    request.engine = &engine;
    request.maxBlockFrames = 128u;
    auto prepared = ventu::execute(request);
    require(prepared.success, "audio engine preparation should pass through facade");

    request.operation = FacadeOperation::StartAudioEngine;
    require(ventu::execute(request).success, "audio engine start should pass through facade");

    std::vector<float> output(256u, 0.0f);
    request.operation = FacadeOperation::RenderAudioBlock;
    request.output = output.data();
    request.frames = 128u;
    require(ventu::execute(request).success, "audio block render should pass through facade");

    request.operation = FacadeOperation::ReadEngineMeters;
    request.trackId = 1u;
    require(ventu::execute(request).success, "meter reads should pass through facade");
}
}

int main() {
    testSingleFacadeGenerationAndMeasurement();
    testSingleFacadeDAWCommands();
    std::cout << "VentuSample unified facade tests passed\n";
    return EXIT_SUCCESS;
}
