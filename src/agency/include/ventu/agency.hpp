#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace ventu::agency {

using Values = std::map<std::string, std::string>;

struct Revision {
    std::uint64_t number{};
    std::string author;
    std::string reason;
    std::uint64_t at_ms{};
    Values state;
};

class Session {
public:
    explicit Session(Values initial = {}) {
        history_.push_back(Revision{0, "system", "initial", 0, std::move(initial)});
        state_ = history_.back().state;
    }

    [[nodiscard]] std::uint64_t revision() const noexcept { return history_.back().number; }
    [[nodiscard]] const Values& state() const noexcept { return state_; }
    [[nodiscard]] const std::vector<Revision>& history() const noexcept { return history_; }

    std::uint64_t apply(const Values& updates, const std::vector<std::string>& removals,
                        const std::string& author, const std::string& reason,
                        std::uint64_t at_ms, std::optional<std::uint64_t> expected = {}) {
        check_identity(author, reason);
        if (expected && *expected != revision()) throw std::runtime_error("stale session revision");
        Values next = state_;
        for (const auto& key : removals) next.erase(key);
        for (const auto& [key, value] : updates) next[key] = value;
        return append(std::move(next), author, reason, at_ms);
    }

    std::uint64_t preview(const Values& updates, const std::vector<std::string>& removals = {}) {
        Values candidate = state_;
        for (const auto& key : removals) candidate.erase(key);
        for (const auto& [key, value] : updates) candidate[key] = value;
        const auto token = next_token_++;
        previews_[token] = {revision(), std::move(candidate)};
        return token;
    }

    std::uint64_t accept_preview(std::uint64_t token, const std::string& author,
                                 const std::string& reason, std::uint64_t at_ms) {
        auto found = previews_.find(token);
        if (found == previews_.end()) throw std::runtime_error("unknown or consumed preview");
        auto staged = std::move(found->second);
        previews_.erase(found);
        if (staged.first != revision()) throw std::runtime_error("stale preview");
        check_identity(author, reason);
        return append(std::move(staged.second), author, reason, at_ms);
    }

    std::uint64_t undo_to(std::uint64_t target, const std::string& author,
                          std::uint64_t at_ms) {
        const auto found = std::find_if(history_.begin(), history_.end(),
            [target](const Revision& row) { return row.number == target; });
        if (found == history_.end()) throw std::runtime_error("revision is outside local history");
        return append(found->state, author, "restore revision " + std::to_string(target), at_ms);
    }

    [[nodiscard]] std::string export_open() const {
        std::string out = "{\"schema\":\"ventusample.session.v1\",\"revision\":" +
                          std::to_string(revision()) + ",\"history\":[";
        bool first_row = true;
        for (const auto& row : history_) {
            if (!first_row) out += ",";
            first_row = false;
            out += "{\"revision\":" + std::to_string(row.number) +
                   ",\"author\":\"" + escape(row.author) + "\",\"reason\":\"" +
                   escape(row.reason) + "\",\"at_ms\":" + std::to_string(row.at_ms) +
                   ",\"state\":{";
            bool first_value = true;
            for (const auto& [key, value] : row.state) {
                if (!first_value) out += ",";
                first_value = false;
                out += "\"" + escape(key) + "\":\"" + escape(value) + "\"";
            }
            out += "}}";
        }
        return out + "]}";
    }

private:
    static void check_identity(const std::string& author, const std::string& reason) {
        if (author.empty() || reason.empty()) throw std::invalid_argument("author and reason are required");
    }
    static std::string escape(const std::string& value) {
        std::string out;
        for (char ch : value) {
            if (ch == '\\' || ch == '"') out.push_back('\\');
            if (ch == '\n') { out += "\\n"; continue; }
            if (ch == '\r') { out += "\\r"; continue; }
            out.push_back(ch);
        }
        return out;
    }
    std::uint64_t append(Values next, const std::string& author,
                         const std::string& reason, std::uint64_t at_ms) {
        const auto next_revision = revision() + 1;
        state_ = std::move(next);
        history_.push_back(Revision{next_revision, author, reason, at_ms, state_});
        return next_revision;
    }

    Values state_;
    std::vector<Revision> history_;
    std::map<std::uint64_t, std::pair<std::uint64_t, Values>> previews_;
    std::uint64_t next_token_{1};
};

struct Action {
    std::vector<std::string> inputs;
    std::vector<std::string> outputs;
    std::string capability;
    bool irreversible{};
    std::function<Values(const Values&)> execute;
};

class ActionRegistry {
public:
    void add(std::string name, Action action) {
        if (name.empty() || action.capability.empty() || !action.execute ||
            actions_.contains(name)) throw std::invalid_argument("invalid or duplicate action");
        actions_.emplace(std::move(name), std::move(action));
    }

    Values run_chain(const std::vector<std::string>& chain, Values values,
                     const std::set<std::string>& grants) const {
        for (const auto& name : chain) {
            const auto& action = get(name);
            if (!grants.contains(action.capability)) throw std::runtime_error("capability denied");
            if (action.irreversible) throw std::runtime_error("irreversible action requires a proposal");
            for (const auto& input : action.inputs)
                if (!values.contains(input)) throw std::runtime_error("action input missing");
            auto output = action.execute(values);
            if (output.size() != action.outputs.size()) throw std::runtime_error("output contract mismatch");
            for (const auto& key : action.outputs)
                if (!output.contains(key)) throw std::runtime_error("declared output missing");
            values.insert(output.begin(), output.end());
            for (const auto& [key, value] : output) values[key] = value;
        }
        return values;
    }

    std::uint64_t propose(const std::string& action_name, Values arguments, std::string summary) {
        const auto& action = get(action_name);
        if (!action.irreversible || summary.empty()) throw std::invalid_argument("proposal must describe an irreversible action");
        const auto token = next_proposal_++;
        proposals_[token] = Proposal{action_name, std::move(arguments), std::move(summary), true};
        return token;
    }

    Values confirm(std::uint64_t token, bool human_confirmed,
                   const std::set<std::string>& grants) {
        auto found = proposals_.find(token);
        if (found == proposals_.end() || !found->second.pending) throw std::runtime_error("proposal unavailable");
        if (!human_confirmed) throw std::runtime_error("human confirmation required");
        const auto& action = get(found->second.action);
        if (!grants.contains(action.capability)) throw std::runtime_error("capability denied");
        auto result = action.execute(found->second.arguments);
        found->second.pending = false;
        return result;
    }

private:
    struct Proposal { std::string action; Values arguments; std::string summary; bool pending; };
    const Action& get(const std::string& name) const {
        const auto found = actions_.find(name);
        if (found == actions_.end()) throw std::runtime_error("action not registered");
        return found->second;
    }
    std::map<std::string, Action> actions_;
    std::map<std::uint64_t, Proposal> proposals_;
    std::uint64_t next_proposal_{1};
};

struct Context {
    bool in_vehicle{};
    bool noisy{};
    bool visual_fatigue{};
    bool one_hand{};
};
struct UiProfile {
    unsigned target_px;
    unsigned text_scale_percent;
    bool voice_primary;
    bool captions;
    bool soft_contrast;
    bool one_hand;
};
inline UiProfile adapt(const Context& c) {
    return {c.in_vehicle || c.one_hand ? 56u : 44u,
            c.visual_fatigue ? 125u : 100u,
            c.in_vehicle, c.noisy, c.visual_fatigue, c.in_vehicle || c.one_hand};
}

struct SharedValue { std::string value; std::string actor; std::uint64_t clock{}; };
inline bool merge(SharedValue& current, const SharedValue& incoming) {
    if (incoming.actor.empty()) throw std::invalid_argument("shared operation needs author");
    if (current.actor.empty() || std::pair{incoming.clock, incoming.actor} >
                                 std::pair{current.clock, current.actor}) {
        current = incoming;
        return true;
    }
    return false;
}

struct Factor { std::string name; std::string source; double weight{}; };
inline std::vector<Factor> explain(std::vector<Factor> factors) {
    std::sort(factors.begin(), factors.end(), [](const Factor& a, const Factor& b) {
        if (std::abs(a.weight) != std::abs(b.weight)) return std::abs(a.weight) > std::abs(b.weight);
        return a.name < b.name;
    });
    return factors;
}

class AttentionBudget {
public:
    bool admit(const std::string& day, unsigned budget, bool urgent) {
        if (day != day_) { day_ = day; used_ = 0; }
        if (urgent) return true;
        if (used_ >= budget) return false;
        ++used_;
        return true;
    }
private:
    std::string day_;
    unsigned used_{};
};

struct PrivacyReceipt {
    std::string subject, data_class, purpose, destination;
    std::uint64_t at_ms{};
};
class PrivacyLedger {
public:
    void record(PrivacyReceipt receipt) {
        if (receipt.subject.empty() || receipt.data_class.empty() ||
            receipt.purpose.empty() || receipt.destination.empty())
            throw std::invalid_argument("privacy receipt is incomplete");
        rows_.push_back(std::move(receipt));
    }
    std::vector<PrivacyReceipt> inspect(const std::string& subject) const {
        std::vector<PrivacyReceipt> result;
        for (const auto& row : rows_) if (row.subject == subject) result.push_back(row);
        return result;
    }
    void forget(const std::string& subject) {
        std::erase_if(rows_, [&](const auto& row) { return row.subject == subject; });
    }
private:
    std::vector<PrivacyReceipt> rows_;
};

class ScopedMemory {
public:
    void put(std::string key, std::string value, std::string scope,
             std::string consumer, std::uint64_t expires_ms) {
        if (key.empty() || scope.empty() || consumer.empty()) throw std::invalid_argument("memory scope missing");
        rows_[std::move(key)] = {std::move(value), std::move(scope), std::move(consumer), expires_ms};
    }
    std::optional<std::string> get(const std::string& key, const std::string& scope,
                                   const std::string& consumer, std::uint64_t now_ms) const {
        const auto found = rows_.find(key);
        if (found == rows_.end() || found->second.scope != scope ||
            found->second.consumer != consumer || now_ms > found->second.expires_ms) return {};
        return found->second.value;
    }
    void forget(const std::string& key) { rows_.erase(key); }
private:
    struct Entry { std::string value, scope, consumer; std::uint64_t expires_ms; };
    std::map<std::string, Entry> rows_;
};

inline void validate_extension(const std::vector<std::string>& actions,
                               const std::set<std::string>& requested,
                               const std::set<std::string>& grants,
                               std::size_t max_steps = 32) {
    static const std::set<std::string> allowlist{
        "session.read", "session.preview", "render.analyze", "preset.inspect", "export.prepare"
    };
    if (actions.size() > max_steps) throw std::runtime_error("extension step budget exceeded");
    if (!std::includes(grants.begin(), grants.end(), requested.begin(), requested.end()))
        throw std::runtime_error("extension capability denied");
    for (const auto& action : actions)
        if (!allowlist.contains(action)) throw std::runtime_error("unsupported extension operation");
}

} // namespace ventu::agency
