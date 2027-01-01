#include "ventu_unifier.hpp"

#include <algorithm>
#include <exception>
#include <functional>
#include <limits>
#include <sstream>
#include <utility>

namespace ventu {
namespace {

constexpr std::size_t kMaxIdentifierBytes = 96u;
constexpr std::size_t kMaxVersionBytes = 32u;
constexpr std::size_t kMaxOperationBytes = 96u;
constexpr std::size_t kMaxMessageBytes = 4096u;

void setError(std::string* target, std::string message) {
    if (target != nullptr) *target = std::move(message);
}

std::string boundedMessage(std::string message) {
    if (message.size() > kMaxMessageBytes) message.resize(kMaxMessageBytes);
    return message;
}

} // namespace

bool VentuUnifier::validIdentifier(std::string_view value) noexcept {
    if (value.empty() || value.size() > kMaxIdentifierBytes) return false;
    return std::all_of(value.begin(), value.end(), [](unsigned char character) {
        return (character >= 'a' && character <= 'z') ||
               (character >= 'A' && character <= 'Z') ||
               (character >= '0' && character <= '9') ||
               character == '-' || character == '_' || character == '.';
    });
}

const char* VentuUnifier::operationName(FacadeOperation operation) noexcept {
    switch (operation) {
    case FacadeOperation::ValidateParameters: return "validate-parameters";
    case FacadeOperation::LoadWave: return "load-wave";
    case FacadeOperation::Render: return "render";
    case FacadeOperation::AnalyzeCadence: return "analyze-cadence";
    case FacadeOperation::MeasureAudio: return "measure-audio";
    case FacadeOperation::WriteWave: return "write-wave";
    case FacadeOperation::WriteMidi: return "write-midi";
    case FacadeOperation::GeneratePack: return "generate-pack";
    case FacadeOperation::ValidateProject: return "validate-project";
    case FacadeOperation::AddTrack: return "add-track";
    case FacadeOperation::AddTake: return "add-take";
    case FacadeOperation::SelectTake: return "select-take";
    case FacadeOperation::SetCompRegion: return "set-comp-region";
    case FacadeOperation::ClearCompRegions: return "clear-comp-regions";
    case FacadeOperation::PrepareAudioEngine: return "prepare-audio-engine";
    case FacadeOperation::ReleaseAudioEngine: return "release-audio-engine";
    case FacadeOperation::StartAudioEngine: return "start-audio-engine";
    case FacadeOperation::StopAudioEngine: return "stop-audio-engine";
    case FacadeOperation::SeekAudioEngine: return "seek-audio-engine";
    case FacadeOperation::SetMasterGain: return "set-master-gain";
    case FacadeOperation::RenderAudioBlock: return "render-audio-block";
    case FacadeOperation::BeginRecording: return "begin-recording";
    case FacadeOperation::CaptureInput: return "capture-input";
    case FacadeOperation::FinishRecording: return "finish-recording";
    case FacadeOperation::CancelRecording: return "cancel-recording";
    case FacadeOperation::ReadEngineMeters: return "read-engine-meters";
    }
    return "unknown-operation";
}

bool VentuUnifier::isRealtimeBoundaryOperation(FacadeOperation operation) noexcept {
    return operation == FacadeOperation::RenderAudioBlock ||
           operation == FacadeOperation::CaptureInput;
}

ComponentSnapshot VentuUnifier::componentSnapshotLocked(
    const ComponentRecord& record) const {
    ComponentSnapshot result;
    result.descriptor = record.descriptor;
    result.state = record.state;
    for (const auto& dependency : record.descriptor.dependencies) {
        const auto found = components_.find(dependency);
        if (found == components_.end() || found->second.state != ComponentState::Ready) {
            result.unsatisfiedDependencies.push_back(dependency);
        }
    }
    result.ready = result.state == ComponentState::Ready &&
                   result.unsatisfiedDependencies.empty();
    return result;
}

bool VentuUnifier::registerComponent(ComponentDescriptor descriptor,
                                     std::string* error) {
    if (!validIdentifier(descriptor.id)) {
        setError(error, "component id must use 1-96 ASCII letters, digits, '.', '_' or '-'");
        return false;
    }
    if (descriptor.version.empty() || descriptor.version.size() > kMaxVersionBytes) {
        setError(error, "component version must contain 1-32 bytes");
        return false;
    }
    if (descriptor.dependencies.size() > kMaxDependencies) {
        setError(error, "component dependency limit exceeded");
        return false;
    }
    for (const auto& dependency : descriptor.dependencies) {
        if (!validIdentifier(dependency) || dependency == descriptor.id) {
            setError(error, "component dependency is invalid or self-referential");
            return false;
        }
    }
    std::sort(descriptor.dependencies.begin(), descriptor.dependencies.end());
    if (std::adjacent_find(descriptor.dependencies.begin(),
                           descriptor.dependencies.end()) != descriptor.dependencies.end()) {
        setError(error, "component dependencies must be unique");
        return false;
    }

    const std::string componentId = descriptor.id;
    {
        std::lock_guard lock(mutex_);
        if (components_.size() >= kMaxComponents) {
            setError(error, "component registry capacity reached");
            return false;
        }
        if (components_.contains(componentId)) {
            setError(error, "component is already registered");
            return false;
        }
        components_.emplace(componentId,
                            ComponentRecord{std::move(descriptor), ComponentState::Starting});
    }

    IntegrationEvent event;
    event.source = componentId;
    event.kind = IntegrationEventKind::ComponentRegistered;
    event.operation = "register-component";
    event.message = "component registered in VentuSample control plane";
    return publish(std::move(event));
}

bool VentuUnifier::setComponentState(std::string_view componentId,
                                     ComponentState state,
                                     std::string* error) {
    if (!validIdentifier(componentId)) {
        setError(error, "component id is invalid");
        return false;
    }
    const std::string id(componentId);
    {
        std::lock_guard lock(mutex_);
        const auto found = components_.find(id);
        if (found == components_.end()) {
            setError(error, "component is not registered");
            return false;
        }
        if (state == ComponentState::Ready) {
            for (const auto& dependency : found->second.descriptor.dependencies) {
                const auto required = components_.find(dependency);
                if (required == components_.end() ||
                    required->second.state != ComponentState::Ready) {
                    setError(error, "component dependencies must be ready before activation");
                    return false;
                }
            }
        }
        found->second.state = state;
    }

    IntegrationEvent event;
    event.source = id;
    event.kind = IntegrationEventKind::ComponentStateChanged;
    event.operation = "set-component-state";
    event.message = state == ComponentState::Ready ? "component ready" :
                    state == ComponentState::Degraded ? "component degraded" :
                    state == ComponentState::Offline ? "component offline" :
                    "component starting";
    return publish(std::move(event));
}

std::optional<ComponentSnapshot> VentuUnifier::component(
    std::string_view componentId) const {
    std::lock_guard lock(mutex_);
    const auto found = components_.find(componentId);
    if (found == components_.end()) return std::nullopt;
    return componentSnapshotLocked(found->second);
}

std::vector<ComponentSnapshot> VentuUnifier::components() const {
    std::lock_guard lock(mutex_);
    std::vector<ComponentSnapshot> result;
    result.reserve(components_.size());
    for (const auto& [id, record] : components_) {
        (void)id;
        result.push_back(componentSnapshotLocked(record));
    }
    return result;
}

IntegrationReport VentuUnifier::validateGraph() const {
    std::lock_guard lock(mutex_);
    IntegrationReport report;
    report.componentCount = components_.size();

    for (const auto& [id, record] : components_) {
        for (const auto& dependency : record.descriptor.dependencies) {
            if (!components_.contains(dependency)) {
                report.diagnostics.push_back(id + " requires missing component " + dependency);
            }
        }
        if (componentSnapshotLocked(record).ready) ++report.readyCount;
    }

    std::map<std::string, unsigned char, std::less<>> marks;
    std::vector<std::string> traversal;
    std::function<void(const std::string&)> visit = [&](const std::string& id) {
        const auto mark = marks[id];
        if (mark == 2u) return;
        if (mark == 1u) {
            const auto first = std::find(traversal.begin(), traversal.end(), id);
            std::ostringstream cycle;
            cycle << "dependency cycle: ";
            for (auto current = first; current != traversal.end(); ++current) {
                if (current != first) cycle << " -> ";
                cycle << *current;
            }
            cycle << " -> " << id;
            report.diagnostics.push_back(cycle.str());
            return;
        }

        marks[id] = 1u;
        traversal.push_back(id);
        const auto found = components_.find(id);
        if (found != components_.end()) {
            for (const auto& dependency : found->second.descriptor.dependencies) {
                if (components_.contains(dependency)) visit(dependency);
            }
        }
        traversal.pop_back();
        marks[id] = 2u;
    };

    for (const auto& [id, record] : components_) {
        (void)record;
        if (marks[id] == 0u) visit(id);
    }

    report.valid = report.diagnostics.empty();
    return report;
}

VentuUnifier::SubscriptionId VentuUnifier::subscribe(
    std::string_view observerId, FeedbackCallback callback, std::string* error) {
    if (!validIdentifier(observerId) || !callback) {
        setError(error, "subscriber id and callback are required");
        return 0u;
    }

    std::lock_guard lock(mutex_);
    if (!components_.contains(observerId)) {
        setError(error, "subscriber component is not registered");
        return 0u;
    }
    if (subscribers_.size() >= kMaxSubscribers) {
        setError(error, "feedback subscriber capacity reached");
        return 0u;
    }
    if (std::any_of(subscribers_.begin(), subscribers_.end(),
                    [observerId](const Subscription& item) {
                        return item.observerId == observerId;
                    })) {
        setError(error, "component already has a feedback subscription");
        return 0u;
    }
    if (nextSubscriptionId_ == std::numeric_limits<SubscriptionId>::max()) {
        setError(error, "feedback subscription identifier exhausted");
        return 0u;
    }

    const auto id = nextSubscriptionId_++;
    subscribers_.push_back({id, std::string(observerId), std::move(callback)});
    return id;
}

bool VentuUnifier::unsubscribe(SubscriptionId subscriptionId) {
    if (subscriptionId == 0u) return false;
    std::lock_guard lock(mutex_);
    const auto found = std::find_if(subscribers_.begin(), subscribers_.end(),
                                    [subscriptionId](const Subscription& item) {
                                        return item.id == subscriptionId;
                                    });
    if (found == subscribers_.end()) return false;
    subscribers_.erase(found);
    return true;
}

bool VentuUnifier::publish(IntegrationEvent event) {
    if (!validIdentifier(event.source) || event.operation.size() > kMaxOperationBytes ||
        event.message.size() > kMaxMessageBytes) {
        return false;
    }

    std::vector<Subscription> subscribers;
    {
        std::lock_guard lock(mutex_);
        if (!components_.contains(event.source) ||
            nextSequence_ == std::numeric_limits<std::uint64_t>::max()) {
            return false;
        }
        event.sequence = nextSequence_++;
        ++eventsPublished_;
        subscribers = subscribers_;
    }

    std::uint64_t delivered = 0u;
    std::uint64_t failed = 0u;
    for (const auto& subscriber : subscribers) {
        try {
            subscriber.callback(event);
            ++delivered;
        } catch (...) {
            ++failed;
        }
    }

    if (delivered != 0u || failed != 0u) {
        std::lock_guard lock(mutex_);
        deliveries_ += delivered;
        callbackFailures_ += failed;
    }
    return true;
}

bool VentuUnifier::emitFeedback(std::string_view source, std::string_view topic,
                                std::string message,
                                std::uint64_t correlationId) {
    if (topic.empty() || topic.size() > kMaxOperationBytes) return false;
    IntegrationEvent event;
    event.source = std::string(source);
    event.kind = IntegrationEventKind::Feedback;
    event.operation = std::string(topic);
    event.message = boundedMessage(std::move(message));
    event.correlationId = correlationId;
    return publish(std::move(event));
}

FacadeResponse VentuUnifier::executeIntegrated(const FacadeRequest& request,
                                               std::string_view source,
                                               std::uint64_t correlationId) {
    FacadeResponse response;
    if (isRealtimeBoundaryOperation(request.operation)) {
        response.message = "realtime block operations bypass the integration bus; use the direct audio-engine path";
        return response;
    }

    const std::string sourceId(source);
    IntegrationEvent started;
    started.source = sourceId;
    started.kind = IntegrationEventKind::OperationStarted;
    started.operation = operationName(request.operation);
    started.correlationId = correlationId;
    started.message = "operation started";
    if (!publish(std::move(started))) {
        response.message = "operation source is not registered or feedback publication was rejected";
        return response;
    }

    try {
        response = ventu::execute(request);
    } catch (const std::exception& exception) {
        response.success = false;
        response.message = exception.what();
    } catch (...) {
        response.success = false;
        response.message = "unknown VentuSample facade failure";
    }

    IntegrationEvent completed;
    completed.source = sourceId;
    completed.kind = response.success ? IntegrationEventKind::OperationSucceeded
                                      : IntegrationEventKind::OperationFailed;
    completed.operation = operationName(request.operation);
    completed.success = response.success;
    completed.correlationId = correlationId;
    completed.message = boundedMessage(response.message.empty()
        ? (response.success ? "operation completed" : "operation failed")
        : response.message);
    (void)publish(std::move(completed));
    return response;
}

UnifierSnapshot VentuUnifier::snapshot() const {
    std::lock_guard lock(mutex_);
    return {components_.size(), subscribers_.size(), eventsPublished_, deliveries_,
            callbackFailures_, nextSequence_ - 1u};
}

} // namespace ventu
