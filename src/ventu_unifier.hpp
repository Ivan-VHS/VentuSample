#pragma once

#include "facade.hpp"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace ventu {

enum class ComponentState : std::uint8_t {
    Starting = 0,
    Ready,
    Degraded,
    Offline
};

enum class IntegrationEventKind : std::uint8_t {
    ComponentRegistered = 0,
    ComponentStateChanged,
    OperationStarted,
    OperationSucceeded,
    OperationFailed,
    Feedback
};

struct ComponentDescriptor final {
    std::string id;
    std::string version;
    std::vector<std::string> dependencies;
};

struct ComponentSnapshot final {
    ComponentDescriptor descriptor;
    ComponentState state{ComponentState::Starting};
    bool ready{false};
    std::vector<std::string> unsatisfiedDependencies;
};

struct IntegrationEvent final {
    std::uint64_t sequence{0u};
    std::uint64_t correlationId{0u};
    std::string source;
    IntegrationEventKind kind{IntegrationEventKind::Feedback};
    std::string operation;
    bool success{true};
    std::string message;
};

struct IntegrationReport final {
    bool valid{false};
    std::size_t componentCount{0u};
    std::size_t readyCount{0u};
    std::vector<std::string> diagnostics;
};

struct UnifierSnapshot final {
    std::size_t componentCount{0u};
    std::size_t subscriberCount{0u};
    std::uint64_t eventsPublished{0u};
    std::uint64_t deliveries{0u};
    std::uint64_t callbackFailures{0u};
    std::uint64_t lastSequence{0u};
};

/*
 * Control-plane integration for the VentuSample modular monolith.
 * Subscribers receive every event, including events emitted by their own
 * component. Callbacks run outside the registry lock and may safely publish
 * follow-up feedback. This class is not safe to call from an audio callback.
 */
class VentuUnifier final {
public:
    using SubscriptionId = std::uint64_t;
    using FeedbackCallback = std::function<void(const IntegrationEvent&)>;

    static constexpr std::size_t kMaxComponents = 64u;
    static constexpr std::size_t kMaxSubscribers = 128u;
    static constexpr std::size_t kMaxDependencies = 16u;

    bool registerComponent(ComponentDescriptor descriptor,
                           std::string* error = nullptr);
    bool setComponentState(std::string_view componentId, ComponentState state,
                           std::string* error = nullptr);
    std::optional<ComponentSnapshot> component(std::string_view componentId) const;
    std::vector<ComponentSnapshot> components() const;
    IntegrationReport validateGraph() const;

    SubscriptionId subscribe(std::string_view observerId, FeedbackCallback callback,
                              std::string* error = nullptr);
    bool unsubscribe(SubscriptionId subscriptionId);
    bool publish(IntegrationEvent event);

    bool emitFeedback(std::string_view source, std::string_view topic,
                      std::string message, std::uint64_t correlationId = 0u);

    /*
     * Routes offline and control-plane commands through the existing facade
     * and broadcasts start/result feedback. RenderAudioBlock and CaptureInput
     * are rejected here; realtime callers must use the direct facade/engine API.
     */
    FacadeResponse executeIntegrated(const FacadeRequest& request,
                                     std::string_view source,
                                     std::uint64_t correlationId = 0u);

    UnifierSnapshot snapshot() const;

private:
    struct ComponentRecord final {
        ComponentDescriptor descriptor;
        ComponentState state{ComponentState::Starting};
    };

    struct Subscription final {
        SubscriptionId id{0u};
        std::string observerId;
        FeedbackCallback callback;
    };

    static bool validIdentifier(std::string_view value) noexcept;
    static const char* operationName(FacadeOperation operation) noexcept;
    static bool isRealtimeBoundaryOperation(FacadeOperation operation) noexcept;
    ComponentSnapshot componentSnapshotLocked(const ComponentRecord& record) const;

    mutable std::mutex mutex_;
    std::map<std::string, ComponentRecord, std::less<>> components_;
    std::vector<Subscription> subscribers_;
    SubscriptionId nextSubscriptionId_{1u};
    std::uint64_t nextSequence_{1u};
    std::uint64_t eventsPublished_{0u};
    std::uint64_t deliveries_{0u};
    std::uint64_t callbackFailures_{0u};
};

} // namespace ventu
