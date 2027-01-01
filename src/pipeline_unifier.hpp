#pragma once

#include "audio_telemetry.hpp"
#include "generator.hpp"

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <string>

namespace ventu::pipeline {

enum class Stage : std::uint8_t { Resolve, Plan, Execute, Commit };

struct Event final {
    std::uint64_t operationId{};
    std::uint64_t sequence{};
    Stage stage{Stage::Resolve};
    bool succeeded{false};
    std::string message;
};

struct DeliveryReport final {
    std::size_t delivered{};
    std::size_t failed{};
};

/*
 * Control-plane feedback only. Listeners are copied under the bus lock and
 * invoked after it is released; callbacks may subscribe/unsubscribe safely.
 * Never publish from an audio device or DSP callback.
 */
class FeedbackBus final {
public:
    using Listener = std::function<void(const Event&)>;

    [[nodiscard]] std::uint64_t beginOperation() noexcept;
    [[nodiscard]] std::uint64_t subscribe(Listener listener);
    [[nodiscard]] bool unsubscribe(std::uint64_t subscriptionId);
    [[nodiscard]] DeliveryReport publish(Event event) const noexcept;

private:
    mutable std::mutex mutex_;
    std::map<std::uint64_t, Listener> listeners_;
    std::uint64_t nextSubscriptionId_{1u};
    std::atomic<std::uint64_t> nextOperationId_{1u};
    mutable std::atomic<std::uint64_t> nextEventSequence_{1u};
};

struct RenderRequest final {
    Parameters parameters;
    int variation{0};
    std::shared_ptr<const AudioBuffer> sourceSample;
    std::filesystem::path outputPath;
    WavExportOptions exportOptions{};
};

struct Diagnostic final {
    Stage stage{Stage::Resolve};
    std::string message;
};

struct ResolvedInput final {
    std::uint64_t operationId{};
    Parameters parameters;
    int variation{0};
    std::shared_ptr<const AudioBuffer> sourceSample;
    std::filesystem::path outputPath;
    WavExportOptions exportOptions{};
};

struct ExecutionPlan final {
    std::uint64_t operationId{};
    Parameters parameters;
    int variation{0};
    std::shared_ptr<const AudioBuffer> sourceSample;
    std::filesystem::path outputPath;
    WavExportOptions exportOptions{};
};

struct ExecutionResult final {
    std::uint64_t operationId{};
    AudioBuffer audio;
    AudioStats stats{};
};

struct CommitReceipt final {
    bool committed{false};
    std::uint64_t operationId{};
    std::filesystem::path outputPath;
    std::size_t frameCount{};
    AudioStats stats{};
    WavExportMetadata metadata{};
};

class Unifier final {
public:
    explicit Unifier(FeedbackBus& feedback,
                     diagnostics::RenderTelemetry* telemetry = nullptr) noexcept;

    [[nodiscard]] bool resolve(const RenderRequest& request,
                               ResolvedInput& resolved,
                               Diagnostic& diagnostic);
    [[nodiscard]] bool plan(const ResolvedInput& resolved,
                            ExecutionPlan& executionPlan,
                            Diagnostic& diagnostic) const;
    [[nodiscard]] bool execute(const ExecutionPlan& executionPlan,
                               ExecutionResult& result,
                               Diagnostic& diagnostic);
    [[nodiscard]] CommitReceipt commit(const ExecutionPlan& executionPlan,
                                       const ExecutionResult& result,
                                       Diagnostic& diagnostic);

    [[nodiscard]] CommitReceipt renderToWave(const RenderRequest& request,
                                             Diagnostic& diagnostic);

private:
    void publish(std::uint64_t operationId, Stage stage,
                 bool succeeded, const std::string& message) const noexcept;
    void failTelemetry() noexcept;

    FeedbackBus& feedback_;
    diagnostics::RenderTelemetry* telemetry_;
};

} // namespace ventu::pipeline
