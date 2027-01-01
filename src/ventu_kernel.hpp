#pragma once

#include "audio_workstation.hpp"
#include "creative_session.hpp"
#include "facade.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace ventu::kernel {

enum class Module : std::uint8_t {
    Application,
    Session,
    Source,
    Chop,
    Pocket,
    Tone,
    Routing,
    Generator,
    Workstation,
    Mastering,
    Analysis,
    Export,
    Reaper,
    Diagnostics
};

enum class EventKind : std::uint8_t {
    Started,
    Progress,
    Completed,
    Failed,
    Warning,
    Measurement
};

inline constexpr std::size_t EventDetailBytes = 160u;

struct FeedbackEvent final {
    std::uint64_t sequence{};
    Module module{Module::Application};
    EventKind kind{EventKind::Progress};
    bool success{true};
    bool sessionRecorded{false};
    std::uint64_t elapsedNs{};
    std::uint64_t frames{};
    std::array<char, EventDetailBytes> detail{};
};

struct FeedbackSnapshot final {
    std::uint64_t lastSequence{};
    std::uint64_t overwrittenEvents{};
    std::size_t observerCount{};
    std::size_t retainedEvents{};
    bool hasLatest{false};
    FeedbackEvent latest{};
};

/*
 * Bounded control-plane event fan-out shared by workstation, generator,
 * analysis, export, diagnostics and external adapters. Observer callbacks run
 * outside the hub lock. This hub is not callback-safe: never publish from an
 * audio render/capture callback.
 */
class FeedbackHub final {
public:
    static constexpr std::size_t HistoryCapacity = 256u;
    static constexpr std::size_t MaxObservers = 16u;

    using Observer = void (*)(void* context, const FeedbackEvent& event) noexcept;

    bool subscribe(Observer observer, void* context) noexcept;
    bool unsubscribe(Observer observer, void* context) noexcept;
    bool publish(FeedbackEvent event) noexcept;

    bool latest(FeedbackEvent& event) const noexcept;
    std::size_t copyHistory(std::span<FeedbackEvent> destination) const noexcept;
    FeedbackSnapshot snapshot() const noexcept;

private:
    struct ObserverSlot final {
        Observer callback{};
        void* context{};
    };

    mutable std::mutex mutex_;
    std::array<ObserverSlot, MaxObservers> observers_{};
    std::array<FeedbackEvent, HistoryCapacity> history_{};
    std::size_t nextHistoryIndex_{};
    std::size_t historySize_{};
    std::uint64_t sequence_{};
    std::uint64_t overwrittenEvents_{};
};

struct KernelSnapshot final {
    FeedbackSnapshot feedback;
    bool sessionAttached{false};
};

/*
 * One control-plane composition point for existing VentuSample services.
 * It routes the public facade and unified workstation chain through one event
 * channel, and can mirror operation state into a CreativeSession journal.
 * The attached session is caller-owned and must outlive the attachment.
 */
class VentuKernel final {
public:
    VentuKernel() = default;
    VentuKernel(const VentuKernel&) = delete;
    VentuKernel& operator=(const VentuKernel&) = delete;

    FeedbackHub& feedback() noexcept { return feedback_; }
    const FeedbackHub& feedback() const noexcept { return feedback_; }

    bool attachSession(session::CreativeSession& session, std::string& error);
    void detachSession() noexcept;

    FacadeResponse execute(const FacadeRequest& request);
    AudioWorkstationReport processWorkstation(
        const std::vector<AudioWorkstationStep>& chain,
        AudioBuffer& audio,
        const AudioWorkstationOptions& options = {});

    /* Domain adapters publish their results through the same bounded channel. */
    bool report(Module module, EventKind kind, bool success,
                std::string_view detail = {}, std::uint64_t frames = 0u,
                std::uint64_t elapsedNs = 0u);

    KernelSnapshot snapshot() const noexcept;

private:
    bool publish(FeedbackEvent event);
    static Module moduleFor(FacadeOperation operation) noexcept;
    static std::string_view moduleName(Module module) noexcept;
    static std::string_view eventName(EventKind kind) noexcept;

    FeedbackHub feedback_;
    mutable std::mutex sessionMutex_;
    session::CreativeSession* session_{};
};

} // namespace ventu::kernel
