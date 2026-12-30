#include "ventu_kernel.hpp"

#include <algorithm>
#include <chrono>
#include <cstring>
#include <exception>
#include <limits>
#include <string>

namespace ventu::kernel {
namespace {

void copyDetail(std::array<char, EventDetailBytes>& destination,
                std::string_view source) noexcept {
    destination.fill('\0');
    const std::size_t amount = std::min(source.size(), destination.size() - 1u);
    if (amount != 0u) std::memcpy(destination.data(), source.data(), amount);
}

bool isRealtimeOperation(FacadeOperation operation) noexcept {
    return operation == FacadeOperation::RenderAudioBlock ||
           operation == FacadeOperation::CaptureInput;
}

std::string_view operationName(FacadeOperation operation) noexcept {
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

std::uint64_t elapsedNanoseconds(std::chrono::steady_clock::time_point start) noexcept {
    const auto elapsed = std::chrono::steady_clock::now() - start;
    const auto value = std::chrono::duration_cast<std::chrono::nanoseconds>(elapsed).count();
    return value > 0 ? static_cast<std::uint64_t>(value) : 0u;
}

} // namespace

bool FeedbackHub::subscribe(Observer observer, void* context) noexcept {
    if (observer == nullptr) return false;
    std::lock_guard lock(mutex_);
    for (const auto& slot : observers_) {
        if (slot.callback == observer && slot.context == context) return true;
    }
    for (auto& slot : observers_) {
        if (slot.callback == nullptr) {
            slot = {observer, context};
            return true;
        }
    }
    return false;
}

bool FeedbackHub::unsubscribe(Observer observer, void* context) noexcept {
    if (observer == nullptr) return false;
    std::lock_guard lock(mutex_);
    for (auto& slot : observers_) {
        if (slot.callback == observer && slot.context == context) {
            slot = {};
            return true;
        }
    }
    return false;
}

bool FeedbackHub::publish(FeedbackEvent event) noexcept {
    std::array<ObserverSlot, MaxObservers> observers{};
    {
        std::lock_guard lock(mutex_);
        if (sequence_ == std::numeric_limits<std::uint64_t>::max()) return false;
        event.sequence = ++sequence_;
        history_[nextHistoryIndex_] = event;
        nextHistoryIndex_ = (nextHistoryIndex_ + 1u) % HistoryCapacity;
        if (historySize_ < HistoryCapacity) {
            ++historySize_;
        } else {
            ++overwrittenEvents_;
        }
        observers = observers_;
    }

    for (const auto& slot : observers) {
        if (slot.callback != nullptr) slot.callback(slot.context, event);
    }
    return true;
}

bool FeedbackHub::latest(FeedbackEvent& event) const noexcept {
    std::lock_guard lock(mutex_);
    if (historySize_ == 0u) return false;
    const std::size_t index = (nextHistoryIndex_ + HistoryCapacity - 1u) % HistoryCapacity;
    event = history_[index];
    return true;
}

std::size_t FeedbackHub::copyHistory(std::span<FeedbackEvent> destination) const noexcept {
    std::lock_guard lock(mutex_);
    const std::size_t amount = std::min(destination.size(), historySize_);
    const std::size_t skipped = historySize_ - amount;
    const std::size_t first = (nextHistoryIndex_ + HistoryCapacity - historySize_ + skipped)
        % HistoryCapacity;
    for (std::size_t index = 0u; index < amount; ++index) {
        destination[index] = history_[(first + index) % HistoryCapacity];
    }
    return amount;
}

FeedbackSnapshot FeedbackHub::snapshot() const noexcept {
    std::lock_guard lock(mutex_);
    FeedbackSnapshot result;
    result.lastSequence = sequence_;
    result.overwrittenEvents = overwrittenEvents_;
    result.retainedEvents = historySize_;
    for (const auto& slot : observers_) {
        if (slot.callback != nullptr) ++result.observerCount;
    }
    if (historySize_ != 0u) {
        const std::size_t index = (nextHistoryIndex_ + HistoryCapacity - 1u) % HistoryCapacity;
        result.latest = history_[index];
        result.hasLatest = true;
    }
    return result;
}

bool VentuKernel::attachSession(session::CreativeSession& session, std::string& error) {
    if (!::ventu::session::validate(session, error)) return false;
    std::lock_guard lock(sessionMutex_);
    session_ = &session;
    error.clear();
    return true;
}

void VentuKernel::detachSession() noexcept {
    std::lock_guard lock(sessionMutex_);
    session_ = nullptr;
}

Module VentuKernel::moduleFor(FacadeOperation operation) noexcept {
    switch (operation) {
    case FacadeOperation::ValidateParameters:
    case FacadeOperation::Render:
    case FacadeOperation::GeneratePack:
        return Module::Generator;
    case FacadeOperation::LoadWave:
        return Module::Source;
    case FacadeOperation::AnalyzeCadence:
    case FacadeOperation::MeasureAudio:
        return Module::Analysis;
    case FacadeOperation::WriteWave:
    case FacadeOperation::WriteMidi:
        return Module::Export;
    default:
        return Module::Workstation;
    }
}

std::string_view VentuKernel::moduleName(Module module) noexcept {
    switch (module) {
    case Module::Application: return "application";
    case Module::Session: return "session";
    case Module::Source: return "source";
    case Module::Chop: return "chop";
    case Module::Pocket: return "pocket";
    case Module::Tone: return "tone";
    case Module::Routing: return "routing";
    case Module::Generator: return "generator";
    case Module::Workstation: return "workstation";
    case Module::Mastering: return "mastering";
    case Module::Analysis: return "analysis";
    case Module::Export: return "export";
    case Module::Reaper: return "reaper";
    case Module::Diagnostics: return "diagnostics";
    }
    return "application";
}

std::string_view VentuKernel::eventName(EventKind kind) noexcept {
    switch (kind) {
    case EventKind::Started: return "kernel.started";
    case EventKind::Progress: return "kernel.progress";
    case EventKind::Completed: return "kernel.completed";
    case EventKind::Failed: return "kernel.failed";
    case EventKind::Warning: return "kernel.warning";
    case EventKind::Measurement: return "kernel.measurement";
    }
    return "kernel.progress";
}

bool VentuKernel::publish(FeedbackEvent event) {
    {
        std::lock_guard lock(sessionMutex_);
        if (session_ != nullptr) {
            std::string error;
            const std::string kind(eventName(event.kind));
            const std::string target(moduleName(event.module));
            const std::string value = event.success ? "ok" : "failed";
            event.sessionRecorded = ::ventu::session::appendEvent(
                *session_, kind, target, value, error);
        }
    }
    return feedback_.publish(event);
}

bool VentuKernel::report(Module module, EventKind kind, bool success,
                         std::string_view detail, std::uint64_t frames,
                         std::uint64_t elapsedNs) {
    FeedbackEvent event;
    event.module = module;
    event.kind = kind;
    event.success = success;
    event.frames = frames;
    event.elapsedNs = elapsedNs;
    copyDetail(event.detail, detail);
    return publish(event);
}

FacadeResponse VentuKernel::execute(const FacadeRequest& request) {
    FacadeResponse response;
    if (isRealtimeOperation(request.operation)) {
        response.message = "real-time audio operations bypass the control-plane kernel; "
                           "call the prepared audio engine directly";
        return response;
    }

    const Module module = moduleFor(request.operation);
    const std::string_view name = operationName(request.operation);
    report(module, EventKind::Started, true, name);
    const auto started = std::chrono::steady_clock::now();

    try {
        response = ::ventu::execute(request);
    } catch (const std::exception& error) {
        response.success = false;
        response.message = error.what();
    } catch (...) {
        response.success = false;
        response.message = "unknown exception while executing VentuSample operation";
    }

    const std::uint64_t frames = response.audio.channels > 0
        ? static_cast<std::uint64_t>(response.audio.frames()) : response.positionFrames;
    report(module, response.success ? EventKind::Completed : EventKind::Failed,
           response.success, response.message.empty() ? name : response.message,
           frames, elapsedNanoseconds(started));
    return response;
}

AudioWorkstationReport VentuKernel::processWorkstation(
    const std::vector<AudioWorkstationStep>& chain,
    AudioBuffer& audio,
    const AudioWorkstationOptions& options) {
    report(Module::Workstation, EventKind::Started, true, "process-workstation-chain",
           static_cast<std::uint64_t>(audio.frames()));
    const auto started = std::chrono::steady_clock::now();

    AudioWorkstationReport result;
    try {
        result = processAudioWorkstationChain(chain, audio, options);
    } catch (const std::exception& error) {
        result.success = false;
        result.message = error.what();
    } catch (...) {
        result.success = false;
        result.message = "unknown exception while processing workstation chain";
    }

    const std::string_view detail = result.success
        ? std::string_view("workstation-chain-complete")
        : result.message.empty() ? std::string_view(result.failedStage)
                                 : std::string_view(result.message);
    report(Module::Workstation, result.success ? EventKind::Completed : EventKind::Failed,
           result.success, detail, static_cast<std::uint64_t>(audio.frames()),
           elapsedNanoseconds(started));
    return result;
}

KernelSnapshot VentuKernel::snapshot() const noexcept {
    KernelSnapshot result;
    result.feedback = feedback_.snapshot();
    {
        std::lock_guard lock(sessionMutex_);
        result.sessionAttached = session_ != nullptr;
    }
    return result;
}

} // namespace ventu::kernel
