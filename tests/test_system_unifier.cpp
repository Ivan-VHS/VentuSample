#include "system_unifier.hpp"

#include <cassert>
#include <cstdint>
#include <string>
#include <vector>

namespace {

void testStandardCatalogAndGraph() {
    ventu::SystemUnifier unifier;
    const auto catalog = ventu::standardModuleCatalog(false, false, false);
    assert(catalog.size() >= 18u);

    std::string error;
    for (const auto& module : catalog)
        assert(unifier.registerModule(module, error));

    assert(unifier.validateGraph(error));
    assert(error.empty());

    const auto modules = unifier.modules();
    assert(modules.size() == catalog.size());

    bool sawDisabledReaper = false;
    bool sawDisabledMusicEngine = false;
    for (const auto& module : modules) {
        if (module.descriptor.id == "reaper-bridge")
            sawDisabledReaper = module.health == ventu::ModuleHealth::Disabled;
        if (module.descriptor.id == "music-engine")
            sawDisabledMusicEngine = module.health == ventu::ModuleHealth::Disabled;
    }
    assert(sawDisabledReaper);
    assert(sawDisabledMusicEngine);
}

void testMissingDependencyAndCycleAreRejected() {
    ventu::SystemUnifier missing;
    std::string error;
    assert(missing.registerModule(
        {"root", "test", "root module", {}, false, ventu::ModuleHealth::Ready}, error));
    assert(missing.registerModule(
        {"child", "test", "child module", {"absent"}, false, ventu::ModuleHealth::Ready}, error));
    assert(!missing.validateGraph(error));
    assert(error.find("missing dependency") != std::string::npos);

    ventu::SystemUnifier cycle;
    assert(cycle.registerModule(
        {"first", "test", "first module", {"second"}, false, ventu::ModuleHealth::Ready}, error));
    assert(cycle.registerModule(
        {"second", "test", "second module", {"first"}, false, ventu::ModuleHealth::Ready}, error));
    assert(!cycle.validateGraph(error));
    assert(error.find("cycle") != std::string::npos);
}

void testRegistrationAndStateBoundaries() {
    ventu::SystemUnifier unifier;
    std::string error;
    assert(unifier.registerModule(
        {"core", "test", "core module", {}, false, ventu::ModuleHealth::Ready}, error));
    assert(!unifier.registerModule(
        {"core", "test", "duplicate", {}, false, ventu::ModuleHealth::Ready}, error));
    assert(!unifier.registerModule(
        {"Bad ID", "test", "invalid id", {}, false, ventu::ModuleHealth::Ready}, error));
    assert(!unifier.setModuleState("unregistered", ventu::ModuleHealth::Busy));
    assert(!unifier.setModuleState("core", ventu::ModuleHealth::Disabled));
    assert(unifier.setModuleState("core", ventu::ModuleHealth::Busy, "rendering"));
    const auto modules = unifier.modules();
    assert(modules.front().health == ventu::ModuleHealth::Busy);
    assert(modules.front().detail == "rendering");
}

void testFeedbackFanoutReentrancyAndFailures() {
    ventu::SystemUnifier unifier;
    std::string error;
    assert(unifier.registerModule(
        {"core", "test", "core module", {}, false, ventu::ModuleHealth::Ready}, error));

    std::uint64_t firstCalls = 0u;
    std::uint64_t selfRemovingCalls = 0u;
    const auto first = unifier.subscribe([&](const ventu::FeedbackEvent& event) {
        assert(event.source == "core");
        ++firstCalls;
    });
    assert(first != 0u);

    std::uint64_t selfRemoving = 0u;
    selfRemoving = unifier.subscribe([&](const ventu::FeedbackEvent&) {
        ++selfRemovingCalls;
        unifier.unsubscribe(selfRemoving);
    });
    assert(selfRemoving != 0u);

    const auto throwing = unifier.subscribe([](const ventu::FeedbackEvent&) {
        throw 1;
    });
    assert(throwing != 0u);

    assert(unifier.publish("core", "test-event", "first"));
    assert(unifier.publish("core", "test-event", "second"));
    assert(firstCalls == 2u);
    assert(selfRemovingCalls == 1u);
    assert(unifier.dispatchFailures() == 2u);

    unifier.unsubscribe(first);
    unifier.unsubscribe(throwing);
    assert(!unifier.publish("missing", "test-event", "not admitted"));
}

void testBoundedFeedbackHistory() {
    ventu::SystemUnifier unifier;
    std::string error;
    assert(unifier.registerModule(
        {"core", "test", "core module", {}, false, ventu::ModuleHealth::Ready}, error));

    for (std::uint64_t index = 0u; index < 300u; ++index)
        assert(unifier.publish("core", "tick", std::to_string(index)));

    const auto history = unifier.recentFeedback();
    assert(history.size() == ventu::SystemUnifier::kMaxFeedbackHistory);
    assert(history.front().sequence == 45u);
    assert(history.back().sequence == 300u);
    assert(history.back().detail == "299");
}

} // namespace

int main() {
    testStandardCatalogAndGraph();
    testMissingDependencyAndCycleAreRejected();
    testRegistrationAndStateBoundaries();
    testFeedbackFanoutReentrancyAndFailures();
    testBoundedFeedbackHistory();
    return 0;
}
