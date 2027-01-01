#ifdef NDEBUG
#undef NDEBUG
#endif

#include "ventu_kernel.hpp"

#include <array>
#include <atomic>
#include <cassert>
#include <cstdint>
#include <string>

namespace {
struct ObserverState final {
    std::atomic<std::uint64_t> calls{0u};
    std::atomic<std::uint64_t> lastSequence{0u};
};

void collect(void* context, const ventu::kernel::FeedbackEvent& event) noexcept {
    auto& state = *static_cast<ObserverState*>(context);
    state.lastSequence.store(event.sequence, std::memory_order_relaxed);
    state.calls.fetch_add(1u, std::memory_order_relaxed);
}

void testBoundedFanoutAndHistory() {
    ventu::kernel::FeedbackHub hub;
    ObserverState state;
    assert(hub.subscribe(&collect, &state));
    assert(hub.subscribe(&collect, &state));

    for (std::uint64_t index = 0u; index < 300u; ++index) {
        ventu::kernel::FeedbackEvent event;
        event.module = ventu::kernel::Module::Diagnostics;
        event.kind = ventu::kernel::EventKind::Measurement;
        event.frames = index;
        assert(hub.publish(event));
    }

    assert(state.calls.load(std::memory_order_relaxed) == 300u);
    assert(state.lastSequence.load(std::memory_order_relaxed) == 300u);

    std::array<ventu::kernel::FeedbackEvent,
               ventu::kernel::FeedbackHub::HistoryCapacity> history{};
    assert(hub.copyHistory(history) == history.size());
    assert(history.front().sequence == 45u);
    assert(history.back().sequence == 300u);
    assert(history.back().frames == 299u);

    const auto snapshot = hub.snapshot();
    assert(snapshot.lastSequence == 300u);
    assert(snapshot.overwrittenEvents == 44u);
    assert(snapshot.retainedEvents == history.size());
    assert(snapshot.observerCount == 1u);
    assert(snapshot.hasLatest);

    assert(hub.unsubscribe(&collect, &state));
    assert(!hub.unsubscribe(&collect, &state));
    ventu::kernel::FeedbackEvent latest;
    assert(hub.latest(latest));
    assert(latest.sequence == 300u);
}

void testKernelFacadeAndSessionFeedback() {
    using namespace ventu;
    kernel::VentuKernel app;
    ObserverState state;
    assert(app.feedback().subscribe(&collect, &state));

    session::CreativeSession session;
    session.sessionId = "kernel-test";
    session.seed = 7u;
    session.presetId = "default";
    session.presetVersion = "1.0";
    session.sampleRate = 44100u;
    session.bpm = 93u;
    session.bars = 4u;
    session.variations = 1u;
    session.swingPercent = 58u;
    std::string error;
    assert(app.attachSession(session, error));

    Parameters parameters;
    parameters.bars = 1;
    parameters.variations = 1;
    FacadeRequest request;
    request.operation = FacadeOperation::ValidateParameters;
    request.parameters = &parameters;
    const auto valid = app.execute(request);
    assert(valid.success);

    request.parameters = nullptr;
    const auto invalid = app.execute(request);
    assert(!invalid.success);
    assert(!invalid.message.empty());

    const auto stateSnapshot = app.snapshot();
    assert(stateSnapshot.sessionAttached);
    assert(stateSnapshot.feedback.lastSequence == 4u);
    assert(stateSnapshot.feedback.retainedEvents == 4u);
    assert(state.calls.load(std::memory_order_relaxed) == 4u);
    assert(session.events.size() == 4u);
    assert(session.events[0].kind == "kernel.started");
    assert(session.events[1].kind == "kernel.completed");
    assert(session.events[2].kind == "kernel.started");
    assert(session.events[3].kind == "kernel.failed");
    assert(session.events.back().target == "generator");

    request.operation = FacadeOperation::RenderAudioBlock;
    const auto rejectedRealtime = app.execute(request);
    assert(!rejectedRealtime.success);
    assert(rejectedRealtime.message.find("real-time") != std::string::npos);
    assert(app.snapshot().feedback.lastSequence == 4u);

    app.detachSession();
    assert(!app.snapshot().sessionAttached);
}

void testDomainFeedbackCanJoinTheSameChannel() {
    ventu::kernel::VentuKernel app;
    assert(app.report(ventu::kernel::Module::Reaper,
                      ventu::kernel::EventKind::Completed, true,
                      "policy-admission-complete", 48000u, 1200u));
    ventu::kernel::FeedbackEvent latest;
    assert(app.feedback().latest(latest));
    assert(latest.module == ventu::kernel::Module::Reaper);
    assert(latest.kind == ventu::kernel::EventKind::Completed);
    assert(latest.frames == 48000u);
    assert(latest.elapsedNs == 1200u);
}
} // namespace

int main() {
    testBoundedFanoutAndHistory();
    testKernelFacadeAndSessionFeedback();
    testDomainFeedbackCanJoinTheSameChannel();
    return 0;
}
