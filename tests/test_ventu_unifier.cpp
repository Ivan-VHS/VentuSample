#include "ventu_unifier.hpp"

#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {

void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

void registerReady(ventu::VentuUnifier& unifier,
                   ventu::ComponentDescriptor descriptor) {
    const auto id = descriptor.id;
    std::string error;
    require(unifier.registerComponent(std::move(descriptor), &error),
            "component registration should succeed");
    require(unifier.setComponentState(id, ventu::ComponentState::Ready, &error),
            "component should become ready after its dependencies");
}

void testAllToAllFeedbackAndSafeCallbacks() {
    ventu::VentuUnifier unifier;
    registerReady(unifier, {"session", "1.0", {}});
    registerReady(unifier, {"generator", "1.0", {"session"}});
    registerReady(unifier, {"meter", "1.0", {"session"}});

    std::vector<std::uint64_t> generatorEvents;
    std::vector<std::uint64_t> meterEvents;
    const auto generatorSubscription = unifier.subscribe(
        "generator", [&](const ventu::IntegrationEvent& event) {
            generatorEvents.push_back(event.sequence);
        });
    const auto meterSubscription = unifier.subscribe(
        "meter", [&](const ventu::IntegrationEvent& event) {
            meterEvents.push_back(event.sequence);
        });
    require(generatorSubscription != 0u && meterSubscription != 0u,
            "both modules should subscribe to the shared feedback stream");

    require(unifier.emitFeedback("generator", "render-quality",
                                 "peak and RMS report ready", 42u),
            "feedback should publish");
    require(!generatorEvents.empty() && !meterEvents.empty(),
            "every registered subscriber should receive every event");
    require(generatorEvents.back() == meterEvents.back(),
            "broadcast subscribers should observe the same event sequence");

    const auto failingSubscription = unifier.subscribe(
        "session", [](const ventu::IntegrationEvent&) {
            throw std::runtime_error("observer failure");
        });
    require(failingSubscription != 0u, "failing observer should be registered");
    require(unifier.emitFeedback("meter", "meter-update", "new meter snapshot"),
            "one subscriber failure must not stop event delivery");
    const auto state = unifier.snapshot();
    require(state.eventsPublished > 0u && state.deliveries > 0u,
            "event and delivery counters should advance");
    require(state.callbackFailures == 1u,
            "callback failures should be isolated and counted");
    require(unifier.unsubscribe(failingSubscription),
            "subscription should be removable");
    require(!unifier.unsubscribe(failingSubscription),
            "removing the same subscription twice should be rejected");

    const auto report = unifier.validateGraph();
    require(report.valid && report.componentCount == 3u && report.readyCount == 3u,
            "healthy component graph should validate");
}

void testDependencyAndRealtimeBoundaries() {
    ventu::VentuUnifier unifier;
    std::string error;
    require(unifier.registerComponent({"session", "1.0", {"missing"}}, &error),
            "registration may precede dependency availability");
    require(!unifier.setComponentState("session", ventu::ComponentState::Ready, &error),
            "component must not become ready with a missing dependency");
    const auto report = unifier.validateGraph();
    require(!report.valid && !report.diagnostics.empty(),
            "missing dependencies must be visible in the integration report");

    require(unifier.registerComponent({"missing", "1.0", {"session"}}, &error),
            "late dependency registration should be accepted for graph validation");
    const auto cycleReport = unifier.validateGraph();
    require(!cycleReport.valid, "dependency cycles must be rejected by graph validation");

    ventu::VentuUnifier liveUnifier;
    require(liveUnifier.registerComponent({"audio-engine", "1.0", {}}, &error),
            "audio engine component should register");
    require(liveUnifier.setComponentState("audio-engine", ventu::ComponentState::Ready),
            "audio engine should become ready");
    const auto before = liveUnifier.snapshot().eventsPublished;
    ventu::FacadeRequest realtimeRequest;
    realtimeRequest.operation = ventu::FacadeOperation::RenderAudioBlock;
    const auto response = liveUnifier.executeIntegrated(realtimeRequest, "audio-engine", 99u);
    require(!response.success && response.message.find("bypass") != std::string::npos,
            "realtime block work must bypass the synchronous feedback bus");
    require(liveUnifier.snapshot().eventsPublished == before,
            "realtime rejection must not publish control-plane events");
}

void testFacadeDispatchFeedback() {
    ventu::VentuUnifier unifier;
    require(unifier.registerComponent({"workstation", "1.0", {}}),
            "workstation should register");
    require(unifier.setComponentState("workstation", ventu::ComponentState::Ready),
            "workstation should become ready");

    std::vector<ventu::IntegrationEventKind> events;
    require(unifier.subscribe("workstation", [&](const ventu::IntegrationEvent& event) {
        events.push_back(event.kind);
    }) != 0u, "workstation feedback subscription should succeed");

    ventu::Parameters parameters;
    parameters.bars = 1;
    parameters.variations = 1;
    ventu::FacadeRequest request;
    request.operation = ventu::FacadeOperation::ValidateParameters;
    request.parameters = &parameters;
    const auto response = unifier.executeIntegrated(request, "workstation", 123u);
    require(response.success, "integrated command should use the existing facade");
    require(events.size() == 2u &&
            events[0] == ventu::IntegrationEventKind::OperationStarted &&
            events[1] == ventu::IntegrationEventKind::OperationSucceeded,
            "facade command should publish start and result feedback");
}

} // namespace

int main() {
    testAllToAllFeedbackAndSafeCallbacks();
    testDependencyAndRealtimeBoundaries();
    testFacadeDispatchFeedback();
    std::cout << "VentuSample unified integration hub tests passed\n";
    return EXIT_SUCCESS;
}
