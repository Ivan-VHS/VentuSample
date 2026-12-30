#include "system_unifier.hpp"

#include <algorithm>
#include <functional>
#include <limits>
#include <set>
#include <utility>

namespace ventu {
namespace {

bool containsNul(std::string_view value) noexcept {
    return value.find('\0') != std::string_view::npos;
}

} // namespace

bool SystemUnifier::validIdentifier(std::string_view value) noexcept {
    if (value.empty() || value.size() > kMaxIdentifierBytes) return false;
    for (const unsigned char character : value) {
        const bool lower = character >= static_cast<unsigned char>('a') &&
                           character <= static_cast<unsigned char>('z');
        const bool digit = character >= static_cast<unsigned char>('0') &&
                           character <= static_cast<unsigned char>('9');
        if (!lower && !digit && character != static_cast<unsigned char>('-') &&
            character != static_cast<unsigned char>('_')) {
            return false;
        }
    }
    return true;
}

bool SystemUnifier::validHealth(ModuleHealth health) noexcept {
    return static_cast<std::uint8_t>(health) <=
           static_cast<std::uint8_t>(ModuleHealth::Failed);
}

bool SystemUnifier::registerModule(ModuleDescriptor descriptor, std::string& error) {
    if (!validIdentifier(descriptor.id)) {
        error = "module id must be a lowercase identifier of at most 64 bytes";
        return false;
    }
    if (descriptor.owner.empty() || descriptor.owner.size() > 96u ||
        descriptor.purpose.empty() || descriptor.purpose.size() > 256u ||
        containsNul(descriptor.owner) || containsNul(descriptor.purpose)) {
        error = "module owner and purpose must be non-empty and bounded";
        return false;
    }
    if (descriptor.dependencies.size() > kMaxDependencies) {
        error = "module dependency limit exceeded";
        return false;
    }
    if (!validHealth(descriptor.initialHealth) ||
        (!descriptor.optional && descriptor.initialHealth == ModuleHealth::Disabled)) {
        error = "module health is invalid for the declared optionality";
        return false;
    }

    std::set<std::string> uniqueDependencies;
    for (const auto& dependency : descriptor.dependencies) {
        if (!validIdentifier(dependency) || dependency == descriptor.id ||
            !uniqueDependencies.insert(dependency).second) {
            error = "module dependencies must be unique, valid and non-self-referential";
            return false;
        }
    }

    std::lock_guard lock(mutex_);
    if (modules_.contains(descriptor.id)) {
        error = "module is already registered: " + descriptor.id;
        return false;
    }
    if (modules_.size() >= kMaxModules) {
        error = "system module limit exceeded";
        return false;
    }

    ModuleEntry entry;
    entry.health = descriptor.initialHealth;
    entry.detail = descriptor.optional && descriptor.initialHealth == ModuleHealth::Disabled
        ? "optional capability is not available in this build"
        : "registered";
    entry.descriptor = std::move(descriptor);
    const std::string moduleId = entry.descriptor.id;
    modules_.emplace(moduleId, std::move(entry));
    error.clear();
    return true;
}

bool SystemUnifier::validateGraph(std::string& error) const {
    std::map<std::string, std::vector<std::string>, std::less<>> graph;
    {
        std::lock_guard lock(mutex_);
        for (const auto& [id, module] : modules_) {
            graph.emplace(id, module.descriptor.dependencies);
        }
    }

    enum class Visit : std::uint8_t { Unseen, Visiting, Complete };
    std::map<std::string, Visit, std::less<>> visits;
    std::function<bool(const std::string&)> visit = [&](const std::string& id) {
        auto& state = visits[id];
        if (state == Visit::Visiting) {
            error = "dependency cycle detected at module: " + id;
            return false;
        }
        if (state == Visit::Complete) return true;
        state = Visit::Visiting;

        const auto node = graph.find(id);
        if (node == graph.end()) {
            error = "module dependency is not registered: " + id;
            return false;
        }
        for (const auto& dependency : node->second) {
            if (!graph.contains(dependency)) {
                error = "module " + id + " requires missing dependency: " + dependency;
                return false;
            }
            if (!visit(dependency)) return false;
        }
        state = Visit::Complete;
        return true;
    };

    for (const auto& [id, dependencies] : graph) {
        (void)dependencies;
        if (!visit(id)) return false;
    }

    error.clear();
    return true;
}

bool SystemUnifier::setModuleState(std::string_view moduleId, ModuleHealth health,
                                   std::string detail) {
    if (!validIdentifier(moduleId) || !validHealth(health) ||
        detail.size() > kMaxDetailBytes || containsNul(detail)) {
        return false;
    }
    return recordFeedback(moduleId, "module-state", std::move(detail), health);
}

bool SystemUnifier::publish(std::string_view source, std::string_view topic,
                            std::string detail) {
    return recordFeedback(source, topic, std::move(detail), std::nullopt);
}

bool SystemUnifier::recordFeedback(std::string_view source, std::string_view topic,
                                   std::string detail,
                                   std::optional<ModuleHealth> nextHealth) {
    if (!validIdentifier(source) || !validIdentifier(topic) ||
        detail.size() > kMaxDetailBytes || containsNul(detail) ||
        (nextHealth && !validHealth(*nextHealth))) {
        return false;
    }

    FeedbackEvent event;
    std::vector<FeedbackHandler> handlers;
    {
        std::lock_guard lock(mutex_);
        const auto module = modules_.find(source);
        if (module == modules_.end() ||
            nextSequence_ == std::numeric_limits<std::uint64_t>::max()) {
            return false;
        }
        if (nextHealth) {
            if (*nextHealth == ModuleHealth::Disabled && !module->second.descriptor.optional)
                return false;
            module->second.health = *nextHealth;
            module->second.detail = detail;
        }

        event.sequence = nextSequence_++;
        event.source = std::string(source);
        event.topic = std::string(topic);
        event.detail = std::move(detail);
        event.health = module->second.health;

        if (feedback_.size() == kMaxFeedbackHistory) feedback_.pop_front();
        feedback_.push_back(event);

        handlers.reserve(subscriptions_.size());
        for (const auto& subscription : subscriptions_)
            handlers.push_back(subscription.handler);
    }

    // Subscribers run outside the registry mutex. They may safely publish or unsubscribe.
    for (const auto& handler : handlers) {
        try {
            handler(event);
        } catch (...) {
            dispatchFailures_.fetch_add(1u, std::memory_order_relaxed);
        }
    }
    return true;
}

std::uint64_t SystemUnifier::subscribe(FeedbackHandler handler) {
    if (!handler) return 0u;
    std::lock_guard lock(mutex_);
    if (nextSubscriptionId_ == std::numeric_limits<std::uint64_t>::max()) return 0u;
    const auto id = nextSubscriptionId_++;
    subscriptions_.push_back({id, std::move(handler)});
    return id;
}

void SystemUnifier::unsubscribe(std::uint64_t subscriptionId) noexcept {
    if (subscriptionId == 0u) return;
    std::lock_guard lock(mutex_);
    std::erase_if(subscriptions_, [subscriptionId](const Subscription& item) {
        return item.id == subscriptionId;
    });
}

std::vector<ModuleSnapshot> SystemUnifier::modules() const {
    std::vector<ModuleSnapshot> result;
    std::lock_guard lock(mutex_);
    result.reserve(modules_.size());
    for (const auto& [id, module] : modules_) {
        (void)id;
        result.push_back({module.descriptor, module.health, module.detail});
    }
    return result;
}

std::vector<FeedbackEvent> SystemUnifier::recentFeedback() const {
    std::vector<FeedbackEvent> result;
    std::lock_guard lock(mutex_);
    result.assign(feedback_.begin(), feedback_.end());
    return result;
}

std::uint64_t SystemUnifier::dispatchFailures() const noexcept {
    return dispatchFailures_.load(std::memory_order_relaxed);
}

std::vector<ModuleDescriptor> standardModuleCatalog(
    bool reaperRuntimeAvailable,
    bool playbackAvailable,
    bool musicEngineAvailable) {
    using Health = ModuleHealth;
    return {
        {"system-unifier", "VentuSample Core", "Module registry and bounded control-plane feedback", {}, false, Health::Ready},
        {"project-graph", "CrateGraph", "Canonical project and session graph", {"system-unifier"}, false, Health::Ready},
        {"source-library", "Source Library", "Local media, source metadata and fingerprints", {"project-graph"}, false, Health::Ready},
        {"chop-desk", "Chop Desk", "Non-destructive slicing and playback mapping", {"project-graph", "source-library"}, false, Health::Ready},
        {"pocket-engine", "Pocket Engine", "Musical time, groove, swing and deterministic variation", {"project-graph"}, false, Health::Ready},
        {"tone-lab", "Tone Lab", "Sampler voices, synthesis and sound design", {"project-graph", "pocket-engine"}, false, Health::Ready},
        {"plugins", "Plugin Manager", "Verified local processor inventory and lifecycle", {"tone-lab"}, false, Health::Ready},
        {"route-graph", "Route Graph", "Explicit audio routing and graph validation", {"tone-lab", "plugins"}, false, Health::Ready},
        {"analysis", "Meter Room", "Signal, sample and project analysis", {"source-library", "route-graph"}, false, Health::Ready},
        {"mastering", "Mastering", "Loudness, peak and final-stage processing", {"analysis", "route-graph"}, false, Health::Ready},
        {"render-engine", "Offline Print", "Deterministic offline rendering", {"project-graph", "route-graph", "mastering"}, false, Health::Ready},
        {"export", "Export", "WAV, MIDI, manifests and pack receipts", {"render-engine"}, false, Health::Ready},
        {"presets", "Preset Store", "Versioned project and sound presets", {"project-graph", "tone-lab"}, false, Health::Ready},
        {"quality", "Quality Loop", "Render and signal quality evidence", {"analysis", "render-engine"}, false, Health::Ready},
        {"composition-rework", "Composition Rework", "Arrangement and musical structure refinement", {"project-graph", "pocket-engine", "tone-lab", "analysis"}, false, Health::Ready},
        {"music-engine", "Ventu Music Engine", "Optional full-song generation companion", {"project-graph"}, true, musicEngineAvailable ? Health::Ready : Health::Disabled},
        {"audio-preview", "Playback Deck", "Optional local-file audition adapter", {"source-library"}, true, playbackAvailable ? Health::Ready : Health::Disabled},
        {"reaper-bridge", "Reaper FFI", "Optional Reaper policy and expression integration", {"system-unifier", "project-graph", "render-engine"}, true, reaperRuntimeAvailable ? Health::Ready : Health::Disabled},
        {"workstation-shell", "Workstation", "Unified desktop entry point and user feedback surface", {"system-unifier", "project-graph", "render-engine", "export", "presets", "plugins", "quality", "composition-rework", "music-engine", "audio-preview", "reaper-bridge"}, false, Health::Ready}
    };
}

const char* moduleHealthName(ModuleHealth health) noexcept {
    switch (health) {
        case ModuleHealth::Disabled: return "disabled";
        case ModuleHealth::Ready: return "ready";
        case ModuleHealth::Busy: return "busy";
        case ModuleHealth::Degraded: return "degraded";
        case ModuleHealth::Failed: return "failed";
        default: return "unknown";
    }
}

} // namespace ventu
