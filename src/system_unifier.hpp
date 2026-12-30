#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <functional>
#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace ventu {

enum class ModuleHealth : std::uint8_t {
    Disabled = 0,
    Ready,
    Busy,
    Degraded,
    Failed
};

struct ModuleDescriptor {
    std::string id;
    std::string owner;
    std::string purpose;
    std::vector<std::string> dependencies;
    bool optional{false};
    ModuleHealth initialHealth{ModuleHealth::Ready};
};

struct ModuleSnapshot {
    ModuleDescriptor descriptor;
    ModuleHealth health{ModuleHealth::Ready};
    std::string detail;
};

struct FeedbackEvent {
    std::uint64_t sequence{};
    std::string source;
    std::string topic;
    std::string detail;
    ModuleHealth health{ModuleHealth::Ready};
};

class SystemUnifier final {
public:
    using FeedbackHandler = std::function<void(const FeedbackEvent&)>;

    static constexpr std::size_t kMaxModules = 64u;
    static constexpr std::size_t kMaxDependencies = 16u;
    static constexpr std::size_t kMaxFeedbackHistory = 256u;
    static constexpr std::size_t kMaxIdentifierBytes = 64u;
    static constexpr std::size_t kMaxDetailBytes = 2048u;

    bool registerModule(ModuleDescriptor descriptor, std::string& error);
    bool validateGraph(std::string& error) const;
    bool setModuleState(std::string_view moduleId, ModuleHealth health,
                        std::string detail = {});
    bool publish(std::string_view source, std::string_view topic,
                 std::string detail = {});
    std::uint64_t subscribe(FeedbackHandler handler);
    void unsubscribe(std::uint64_t subscriptionId) noexcept;

    std::vector<ModuleSnapshot> modules() const;
    std::vector<FeedbackEvent> recentFeedback() const;
    std::uint64_t dispatchFailures() const noexcept;

private:
    struct ModuleEntry {
        ModuleDescriptor descriptor;
        ModuleHealth health{ModuleHealth::Ready};
        std::string detail;
    };

    struct Subscription {
        std::uint64_t id{};
        FeedbackHandler handler;
    };

    static bool validIdentifier(std::string_view value) noexcept;
    static bool validHealth(ModuleHealth health) noexcept;
    bool recordFeedback(std::string_view source, std::string_view topic,
                        std::string detail,
                        std::optional<ModuleHealth> nextHealth);

    mutable std::mutex mutex_;
    std::map<std::string, ModuleEntry, std::less<>> modules_;
    std::vector<Subscription> subscriptions_;
    std::deque<FeedbackEvent> feedback_;
    std::uint64_t nextSequence_{1u};
    std::uint64_t nextSubscriptionId_{1u};
    std::atomic<std::uint64_t> dispatchFailures_{0u};
};

std::vector<ModuleDescriptor> standardModuleCatalog(
    bool reaperRuntimeAvailable,
    bool playbackAvailable,
    bool musicEngineAvailable);

const char* moduleHealthName(ModuleHealth health) noexcept;

} // namespace ventu
