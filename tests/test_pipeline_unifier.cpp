#include "pipeline_unifier.hpp"

#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

std::vector<char> readBytes(const std::filesystem::path& path) {
    std::ifstream input(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
}
}

int main() {
    using namespace ventu;
    using namespace ventu::pipeline;

    FeedbackBus bus;
    std::vector<Event> events;
    const auto first = bus.subscribe([&](const Event& event) { events.push_back(event); });
    const auto second = bus.subscribe([](const Event&) {
        throw std::runtime_error("observer is isolated from rendering");
    });
    require(first != 0u && second != 0u, "listeners should receive unique subscription ids");

    Event probe;
    const auto delivery = bus.publish(probe);
    require(delivery.delivered == 1u && delivery.failed == 1u,
            "observer exceptions should be counted without stopping other listeners");
    require(bus.unsubscribe(second), "listener should be removable");
    require(!bus.unsubscribe(second), "removing a listener twice should report no change");

    diagnostics::RenderTelemetry telemetry;
    Unifier unifier(bus, &telemetry);

    Parameters parameters;
    parameters.bars = 1;
    parameters.variations = 1;
    parameters.sampleRate = 48000;

    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto base = std::filesystem::temp_directory_path()
        / ("ventusample-unifier-" + std::to_string(stamp));
    const auto outputA = base.string() + "-a.wav";
    const auto outputB = base.string() + "-b.wav";

    RenderRequest request;
    request.parameters = parameters;
    request.variation = 0;
    request.outputPath = outputA;

    Diagnostic diagnostic;
    ResolvedInput resolved;
    require(unifier.resolve(request, resolved, diagnostic),
            "valid generation parameters should resolve");
    require(resolved.operationId != 0u, "resolved request should receive an operation id");

    ExecutionPlan plan;
    require(unifier.plan(resolved, plan, diagnostic),
            "resolved input should produce an execution plan");

    ExecutionResult executed;
    require(unifier.execute(plan, executed, diagnostic),
            "plan should execute through the canonical generator");
    require(!executed.audio.samples.empty() && executed.stats.peak >= 0.0,
            "execution should return measured audio");

    const auto receipt = unifier.commit(plan, executed, diagnostic);
    require(receipt.committed, "commit should write the requested WAV");
    require(receipt.frameCount == executed.audio.frames(),
            "commit receipt should report the rendered frame count");
    require(std::filesystem::is_regular_file(outputA),
            "commit should create a regular WAV file");

    request.outputPath = outputB;
    const auto secondReceipt = unifier.renderToWave(request, diagnostic);
    require(secondReceipt.committed, "combined resolve-plan-execute-commit should succeed");
    require(secondReceipt.operationId != receipt.operationId,
            "a shared feedback bus should assign unique operation identities across unifiers");
    const auto successfulTelemetry = telemetry.snapshot();
    require(!successfulTelemetry.active && successfulTelemetry.succeeded,
            "successful pipeline should close render telemetry as successful");
    require(readBytes(outputA) == readBytes(outputB),
            "identical seeded inputs should produce identical committed WAV bytes");

    require(events.size() >= 9u, "feedback bus should observe the pipeline lifecycle");
    for (std::size_t index = 1u; index < events.size(); ++index) {
        require(events[index].sequence > events[index - 1u].sequence,
                "feedback events should have monotonically increasing sequence numbers");
    }

    RenderRequest invalid = request;
    invalid.outputPath.clear();
    ResolvedInput rejected;
    require(!unifier.resolve(invalid, rejected, diagnostic),
            "missing output path must be rejected before execution");
    require(diagnostic.stage == Stage::Resolve && !diagnostic.message.empty(),
            "resolve failure should provide a stage-specific diagnostic");

    auto malformedSource = std::make_shared<AudioBuffer>();
    malformedSource->channels = 0;
    request.sourceSample = malformedSource;
    require(!unifier.resolve(request, rejected, diagnostic),
            "invalid imported audio must be rejected at the boundary");

    std::error_code ignored;
    std::filesystem::remove(outputA, ignored);
    std::filesystem::remove(outputB, ignored);

    const auto telemetrySnapshot = telemetry.snapshot();
    require(!telemetrySnapshot.active && !telemetrySnapshot.succeeded,
            "a rejected follow-up operation should close telemetry with a failed status");

    std::cout << "VentuSample unified pipeline tests passed.\n";
    return 0;
}
