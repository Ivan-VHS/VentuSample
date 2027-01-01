#include "pipeline_unifier.hpp"

#include <algorithm>
#include <cmath>
#include <exception>
#include <limits>
#include <utility>
#include <vector>

namespace ventu::pipeline {
namespace {

constexpr std::size_t kMaximumRenderFrames = 20'000'000u;

std::uint64_t takeIdentifier(std::atomic<std::uint64_t>& next) noexcept {
    auto current = next.load(std::memory_order_relaxed);
    while (current != 0u && current != std::numeric_limits<std::uint64_t>::max()) {
        if (next.compare_exchange_weak(current, current + 1u,
                                        std::memory_order_relaxed,
                                        std::memory_order_relaxed)) {
            return current;
        }
    }
    return 0u;
}

bool validSource(const AudioBuffer& audio, std::string& error) {
    if ((audio.channels != 1 && audio.channels != 2)
        || audio.sampleRate < 8000 || audio.sampleRate > 192000
        || audio.samples.empty()
        || audio.samples.size() % static_cast<std::size_t>(audio.channels) != 0u
        || audio.frames() > kMaximumRenderFrames) {
        error = "source audio has an unsupported format or exceeds the frame limit";
        return false;
    }
    if (!std::all_of(audio.samples.begin(), audio.samples.end(),
                     [](float sample) { return std::isfinite(sample); })) {
        error = "source audio contains a non-finite sample";
        return false;
    }
    return true;
}

bool validRenderedAudio(const AudioBuffer& audio, std::string& error) {
    if ((audio.channels != 1 && audio.channels != 2)
        || audio.sampleRate < 8000 || audio.sampleRate > 192000
        || audio.samples.empty()
        || audio.samples.size() % static_cast<std::size_t>(audio.channels) != 0u
        || audio.frames() > kMaximumRenderFrames) {
        error = "renderer returned an unsupported or oversized audio buffer";
        return false;
    }
    if (!std::all_of(audio.samples.begin(), audio.samples.end(),
                     [](float sample) { return std::isfinite(sample); })) {
        error = "renderer returned a non-finite sample";
        return false;
    }
    return true;
}

} // namespace

std::uint64_t FeedbackBus::beginOperation() noexcept {
    return takeIdentifier(nextOperationId_);
}

std::uint64_t FeedbackBus::subscribe(Listener listener) {
    if (!listener) return 0u;
    std::lock_guard lock(mutex_);
    if (nextSubscriptionId_ == 0u ||
        nextSubscriptionId_ == std::numeric_limits<std::uint64_t>::max()) {
        return 0u;
    }
    const auto id = nextSubscriptionId_++;
    listeners_.emplace(id, std::move(listener));
    return id;
}

bool FeedbackBus::unsubscribe(std::uint64_t subscriptionId) {
    if (subscriptionId == 0u) return false;
    std::lock_guard lock(mutex_);
    return listeners_.erase(subscriptionId) != 0u;
}

DeliveryReport FeedbackBus::publish(Event event) const noexcept {
    event.sequence = takeIdentifier(nextEventSequence_);
    if (event.sequence == 0u) return {0u, 1u};
    std::vector<Listener> listeners;
    try {
        {
            std::lock_guard lock(mutex_);
            listeners.reserve(listeners_.size());
            for (const auto& [id, listener] : listeners_) {
                (void)id;
                listeners.push_back(listener);
            }
        }
    } catch (...) {
        return {0u, 1u};
    }

    DeliveryReport report;
    for (const auto& listener : listeners) {
        try {
            listener(event);
            ++report.delivered;
        } catch (...) {
            // A UI/observer failure must not invalidate a render operation.
            ++report.failed;
        }
    }
    return report;
}

Unifier::Unifier(FeedbackBus& feedback,
                 diagnostics::RenderTelemetry* telemetry) noexcept
    : feedback_(feedback), telemetry_(telemetry) {}

void Unifier::publish(std::uint64_t operationId, Stage stage,
                      bool succeeded, const std::string& message) const noexcept {
    try {
        (void)feedback_.publish(Event{operationId, 0u, stage, succeeded, message});
    } catch (...) {
        // Feedback is observational; allocation failure must not terminate a render.
    }
}

void Unifier::failTelemetry() noexcept {
    if (telemetry_ != nullptr) telemetry_->finish(false);
}

bool Unifier::resolve(const RenderRequest& request, ResolvedInput& resolved,
                      Diagnostic& diagnostic) {
    resolved = {};
    diagnostic = {};
    const auto operationId = feedback_.beginOperation();
    resolved.operationId = operationId;
    if (operationId == 0u) {
        diagnostic = {Stage::Resolve, "pipeline operation id space is exhausted"};
    }

    const auto parameterError = diagnostic.message.empty()
        ? validate(request.parameters) : diagnostic.message;
    if (!parameterError.empty()) {
        diagnostic = {Stage::Resolve, parameterError};
    } else if (request.variation < 0 ||
               request.variation >= request.parameters.variations) {
        diagnostic = {Stage::Resolve, "variation is outside the configured generation range"};
    } else if (request.outputPath.empty()) {
        diagnostic = {Stage::Resolve, "an output path is required"};
    } else if (request.sourceSample != nullptr) {
        std::string sourceError;
        if (!validSource(*request.sourceSample, sourceError)) {
            diagnostic = {Stage::Resolve, std::move(sourceError)};
        }
    }

    if (!diagnostic.message.empty()) {
        publish(operationId, Stage::Resolve, false, diagnostic.message);
        failTelemetry();
        return false;
    }

    resolved.parameters = request.parameters;
    resolved.variation = request.variation;
    resolved.sourceSample = request.sourceSample;
    resolved.outputPath = request.outputPath;
    resolved.exportOptions = request.exportOptions;

    if (telemetry_ != nullptr) {
        telemetry_->beginJob(1u);
        telemetry_->setStage(diagnostics::RenderStage::Preflight, 0u);
    }
    publish(operationId, Stage::Resolve, true, "render request resolved");
    return true;
}

bool Unifier::plan(const ResolvedInput& resolved, ExecutionPlan& executionPlan,
                   Diagnostic& diagnostic) const {
    executionPlan = {};
    diagnostic = {};

    if (resolved.operationId == 0u || resolved.outputPath.empty()) {
        diagnostic = {Stage::Plan, "resolved render input is incomplete"};
    } else {
        const auto parameterError = validate(resolved.parameters);
        if (!parameterError.empty()) {
            diagnostic = {Stage::Plan, parameterError};
        } else if (resolved.variation < 0 ||
                   resolved.variation >= resolved.parameters.variations) {
            diagnostic = {Stage::Plan, "variation is outside the configured generation range"};
        } else if (resolved.sourceSample != nullptr) {
            std::string sourceError;
            if (!validSource(*resolved.sourceSample, sourceError)) {
                diagnostic = {Stage::Plan, std::move(sourceError)};
            }
        }
    }

    if (!diagnostic.message.empty()) {
        publish(resolved.operationId, Stage::Plan, false, diagnostic.message);
        if (telemetry_ != nullptr) telemetry_->finish(false);
        return false;
    }

    executionPlan.operationId = resolved.operationId;
    executionPlan.parameters = resolved.parameters;
    executionPlan.variation = resolved.variation;
    executionPlan.sourceSample = resolved.sourceSample;
    executionPlan.outputPath = resolved.outputPath;
    executionPlan.exportOptions = resolved.exportOptions;
    publish(resolved.operationId, Stage::Plan, true, "deterministic offline render plan created");
    return true;
}

bool Unifier::execute(const ExecutionPlan& executionPlan, ExecutionResult& result,
                      Diagnostic& diagnostic) {
    result = {};
    diagnostic = {};

    if (executionPlan.operationId == 0u || executionPlan.outputPath.empty()) {
        diagnostic = {Stage::Execute, "execution plan is incomplete"};
        publish(executionPlan.operationId, Stage::Execute, false, diagnostic.message);
        failTelemetry();
        return false;
    }

    if (telemetry_ != nullptr) {
        telemetry_->setStage(diagnostics::RenderStage::Rendering, 0u);
    }

    try {
        result.audio = render(executionPlan.parameters, executionPlan.variation,
                              {}, executionPlan.sourceSample.get());
    } catch (const std::exception& error) {
        diagnostic = {Stage::Execute, error.what()};
    } catch (...) {
        diagnostic = {Stage::Execute, "offline renderer failed with an unknown exception"};
    }

    if (diagnostic.message.empty() && !validRenderedAudio(result.audio, diagnostic.message)) {
        diagnostic.stage = Stage::Execute;
    }

    if (!diagnostic.message.empty()) {
        publish(executionPlan.operationId, Stage::Execute, false, diagnostic.message);
        failTelemetry();
        return false;
    }

    result.operationId = executionPlan.operationId;
    result.stats = measure(result.audio);
    if (telemetry_ != nullptr) {
        telemetry_->recordBufferSamples(static_cast<std::uint64_t>(result.audio.samples.size()));
        telemetry_->setStage(diagnostics::RenderStage::Processing, 0u);
    }
    result.stats = measure(result.audio);
    if (telemetry_ != nullptr) {
        telemetry_->setStage(diagnostics::RenderStage::Measuring, 0u);
    }
    publish(executionPlan.operationId, Stage::Execute, true, "offline audio rendered and measured");
    return true;
}

CommitReceipt Unifier::commit(const ExecutionPlan& executionPlan,
                              const ExecutionResult& result,
                              Diagnostic& diagnostic) {
    CommitReceipt receipt;
    diagnostic = {};

    if (executionPlan.operationId == 0u ||
        executionPlan.operationId != result.operationId ||
        executionPlan.outputPath.empty()) {
        diagnostic = {Stage::Commit, "execution result does not match the render plan"};
        publish(executionPlan.operationId, Stage::Commit, false, diagnostic.message);
        failTelemetry();
        return receipt;
    }

    std::string audioError;
    if (!validRenderedAudio(result.audio, audioError)) {
        diagnostic = {Stage::Commit, std::move(audioError)};
        publish(executionPlan.operationId, Stage::Commit, false, diagnostic.message);
        failTelemetry();
        return receipt;
    }

    if (telemetry_ != nullptr) {
        telemetry_->setStage(diagnostics::RenderStage::Exporting, 0u);
    }

    std::string writeError;
    WavExportMetadata metadata;
    if (!writeWave(executionPlan.outputPath, result.audio, writeError,
                   executionPlan.exportOptions, &metadata)) {
        diagnostic = {Stage::Commit, writeError.empty() ? "WAV export failed" : writeError};
        publish(executionPlan.operationId, Stage::Commit, false, diagnostic.message);
        failTelemetry();
        return receipt;
    }

    if (telemetry_ != nullptr) {
        telemetry_->recordFileCompleted(0u);
        telemetry_->finish(true);
    }

    receipt.committed = true;
    receipt.operationId = executionPlan.operationId;
    receipt.outputPath = executionPlan.outputPath;
    receipt.frameCount = result.audio.frames();
    receipt.stats = result.stats;
    receipt.metadata = metadata;
    publish(executionPlan.operationId, Stage::Commit, true, "WAV export committed");
    return receipt;
}

CommitReceipt Unifier::renderToWave(const RenderRequest& request,
                                    Diagnostic& diagnostic) {
    ResolvedInput resolved;
    ExecutionPlan executionPlan;
    ExecutionResult result;
    CommitReceipt receipt;

    if (!resolve(request, resolved, diagnostic)) return receipt;
    if (!plan(resolved, executionPlan, diagnostic)) {
        failTelemetry();
        return receipt;
    }
    if (!execute(executionPlan, result, diagnostic)) return receipt;
    receipt = commit(executionPlan, result, diagnostic);
    return receipt;
}

} // namespace ventu::pipeline
