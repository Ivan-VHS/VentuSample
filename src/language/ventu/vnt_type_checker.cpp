#include "vnt_frontend.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <utility>

namespace ventu::vnt {
namespace {

constexpr std::array<std::string_view, 6> required_budget_fields{
    "input_bytes", "output_bytes", "max_frames", "working_set",
    "max_nodes", "max_parallel_branches"
};

struct AudioType {
    std::uint32_t sample_rate_hz = 0u;
    std::string sample_format;
    std::string channel_layout;
    std::uint64_t frames = 0u;
};

struct EnvelopeType {
    std::uint32_t sample_rate_hz = 0u;
    long double attack_ms = 0.0L;
    long double release_ms = 0.0L;
};

struct TypedValue {
    std::variant<AudioType, EnvelopeType> data;
};

class TypeChecker {
public:
    explicit TypeChecker(const Module& module) : module_(module) {}

    CheckResult run() {
        validate_module_header();
        build_symbol_table();
        validate_budgets();
        validate_seed();
        build_topological_order();
        if (has_errors()) return {std::move(diagnostics_), std::move(order_)};

        for (const auto& name : order_) {
            const auto found = symbols_.find(name);
            if (found == symbols_.end()) continue;
            const auto& statement = *found->second;
            const auto typed = type_statement(statement);
            if (typed.has_value()) typed_values_.emplace(name, *typed);
        }
        validate_exports();
        validate_graph_consumption();
        return {std::move(diagnostics_), std::move(order_)};
    }

private:
    void report(std::string code, std::string message, SourceSpan span = {}) {
        diagnostics_.push_back({std::move(code), std::move(message), span});
    }

    [[nodiscard]] bool has_errors() const noexcept { return !diagnostics_.empty(); }

    void validate_module_header() {
        if (module_.project_name.empty()) report("VNT-T001", "project name must not be empty");
        if (module_.target != "offline_render") {
            report("VNT-T001", "only the offline_render target is implemented in this Ventu frontend");
        }
        if (module_.sample_rate_hz < 8'000u || module_.sample_rate_hz > 384'000u) {
            report("VNT-T002", "sample rate must be between 8,000 and 384,000 Hz");
        }
        if (module_.sample_format != "pcm16" && module_.sample_format != "pcm24"
            && module_.sample_format != "f32" && module_.sample_format != "f64") {
            report("VNT-T002", "unsupported output sample format: " + module_.sample_format);
        }
        if (module_.channel_layout != "mono" && module_.channel_layout != "stereo") {
            report("VNT-T002", "the first graph checker supports mono and stereo layouts only");
        }
        if (module_.graph_name.empty()) report("VNT-T002", "graph name must not be empty");
    }

    void build_symbol_table() {
        if (module_.statements.empty()) report("VNT-T002", "graph must contain at least one declaration");
        for (const auto& statement : module_.statements) {
            if (!symbols_.emplace(statement.name, &statement).second) {
                report("VNT-T003", "duplicate graph value: " + statement.name, statement.span);
            }
        }
    }

    void validate_budgets() {
        for (const auto& field : module_.budgets) {
            const bool known_field = std::find(required_budget_fields.begin(), required_budget_fields.end(), field.name)
                != required_budget_fields.end();
            if (!known_field) {
                report("VNT-T004", "unknown budget field: " + field.name, field.span);
                continue;
            }
            if (!budget_values_.emplace(field.name, field.amount).second) {
                report("VNT-T003", "duplicate budget field: " + field.name, field.span);
            }
            if (field.comparison != "at_most") {
                report("VNT-T004", "the executable v1 subset requires at_most for resource budgets", field.span);
            }
            if (!std::isfinite(field.amount.value) || field.amount.value <= 0.0L) {
                report("VNT-T004", "budget values must be positive finite quantities", field.span);
            }
        }
        for (const auto field : required_budget_fields) {
            if (!budget_values_.contains(std::string(field))) {
                report("VNT-T004", "missing required budget field: " + std::string(field));
            }
        }
        validate_budget_unit("input_bytes", {"bytes", "MiB"});
        validate_budget_unit("output_bytes", {"bytes", "MiB"});
        validate_budget_unit("working_set", {"bytes", "MiB"});
        validate_budget_unit("max_frames", {"", "frames"});
        validate_budget_unit("max_nodes", {""});
        validate_budget_unit("max_parallel_branches", {""});
        const auto input_budget = budget_bytes("input_bytes");
        (void)input_budget;
        const auto node_limit = budget_integer("max_nodes");
        const auto parallel_limit = budget_integer("max_parallel_branches");
        (void)parallel_limit;
        if (node_limit.has_value() && *node_limit > 256u) {
            report("VNT-T004", "max_nodes exceeds the v1 frontend limit of 256");
        }
        const auto frame_limit = budget_integer("max_frames");
        if (frame_limit.has_value() && *frame_limit > 48'000'000u) {
            report("VNT-T004", "max_frames exceeds the v1 frontend limit of 48,000,000");
        }
        if (node_limit.has_value() && module_.statements.size() > *node_limit) {
            report("VNT-T004", "graph declaration count exceeds max_nodes");
        }
    }

    void validate_budget_unit(std::string_view name, std::initializer_list<std::string_view> allowed) {
        const auto found = budget_values_.find(std::string(name));
        if (found == budget_values_.end()) return;
        if (std::find(allowed.begin(), allowed.end(), found->second.unit) == allowed.end()) {
            report("VNT-T004", "budget '" + std::string(name) + "' has an incompatible unit");
        }
    }

    std::optional<std::uint64_t> budget_integer(std::string_view name) {
        const auto found = budget_values_.find(std::string(name));
        if (found == budget_values_.end()) return std::nullopt;
        const auto value = found->second.value;
        if (!std::isfinite(value) || std::floor(value) != value || value < 1.0L
            || value > static_cast<long double>(std::numeric_limits<std::uint64_t>::max())) {
            report("VNT-T004", "budget '" + std::string(name) + "' must be a positive integer");
            return std::nullopt;
        }
        return static_cast<std::uint64_t>(value);
    }

    std::optional<std::uint64_t> budget_bytes(std::string_view name) {
        const auto found = budget_values_.find(std::string(name));
        if (found == budget_values_.end()) return std::nullopt;
        long double bytes = found->second.value;
        if (found->second.unit == "MiB") bytes *= 1024.0L * 1024.0L;
        if (!std::isfinite(bytes) || bytes < 1.0L || std::floor(bytes) != bytes
            || bytes > static_cast<long double>(std::numeric_limits<std::uint64_t>::max())) {
            report("VNT-T004", "budget '" + std::string(name) + "' must be a positive whole-byte value");
            return std::nullopt;
        }
        return static_cast<std::uint64_t>(bytes);
    }

    void validate_seed() {
        if (!module_.seed.has_value()) return;
        if (module_.seed->algorithm.empty() || module_.seed->version == 0u) {
            report("VNT-T005", "seed declarations require a named algorithm and non-zero version", module_.seed->span);
        }
        // The frontend validates seed provenance only; it does not execute a PRNG.
    }

    void collect_references(const Value& value, std::vector<std::string>& references) {
        if (const auto* identifier = std::get_if<IdentifierValue>(&value.data)) {
            references.push_back(identifier->value);
        } else if (const auto* nested = std::get_if<Value::NestedCall>(&value.data)) {
            if (*nested) {
                for (const auto& argument : (*nested)->positional) collect_references(argument, references);
            }
        }
    }

    std::vector<std::string> dependencies(const GraphStatement& statement) {
        std::vector<std::string> result;
        for (const auto& argument : statement.expression.positional) collect_references(argument, result);
        return result;
    }

    void build_topological_order() {
        std::unordered_map<std::string, unsigned char> state;
        for (const auto& statement : module_.statements) {
            visit(statement.name, state);
        }
    }

    void visit(const std::string& name, std::unordered_map<std::string, unsigned char>& state) {
        const auto current_state = state[name];
        if (current_state == 2u) return;
        if (current_state == 1u) {
            const auto found = symbols_.find(name);
            report("VNT-T006", "graph contains a dependency cycle at: " + name,
                   found == symbols_.end() ? SourceSpan{} : found->second->span);
            return;
        }
        const auto found = symbols_.find(name);
        if (found == symbols_.end()) {
            report("VNT-T007", "graph references an unknown value: " + name);
            return;
        }
        state[name] = 1u;
        for (const auto& dependency : dependencies(*found->second)) visit(dependency, state);
        state[name] = 2u;
        order_.push_back(name);
    }

    const Value* named_argument(const CallExpr& call, std::string_view name) const {
        const auto found = std::find_if(call.named.begin(), call.named.end(), [name](const CallArgument& argument) {
            return argument.name == name;
        });
        return found == call.named.end() ? nullptr : &found->value;
    }

    bool validate_named_arguments(const CallExpr& call, std::initializer_list<std::string_view> allowed) {
        bool valid = true;
        std::unordered_set<std::string> seen;
        for (const auto& argument : call.named) {
            if (!seen.insert(argument.name).second) {
                report("VNT-T008", "duplicate named argument: " + argument.name, argument.span);
                valid = false;
                continue;
            }
            if (std::find(allowed.begin(), allowed.end(), argument.name) == allowed.end()) {
                report("VNT-T008", "unknown argument '" + argument.name + "' for " + call.callee, argument.span);
                valid = false;
            }
        }
        return valid;
    }

    std::optional<Quantity> required_quantity(const CallExpr& call, std::string_view name,
                                               std::string_view expected_unit, SourceSpan span) {
        const auto* value = named_argument(call, name);
        if (value == nullptr) {
            report("VNT-T008", "missing required argument '" + std::string(name) + "'", span);
            return std::nullopt;
        }
        const auto* quantity_value = std::get_if<Quantity>(&value->data);
        if (quantity_value == nullptr) {
            report("VNT-T008", "argument '" + std::string(name) + "' must use unit " + std::string(expected_unit), value->span);
            return std::nullopt;
        }
        Quantity normalized = *quantity_value;
        if (expected_unit == "Hz" && normalized.unit == "kHz") {
            normalized.value *= 1000.0L;
            normalized.unit = "Hz";
        } else if (expected_unit == "ms" && normalized.unit == "s") {
            normalized.value *= 1000.0L;
            normalized.unit = "ms";
        }
        if (normalized.unit != expected_unit) {
            report("VNT-T008", "argument '" + std::string(name) + "' must use unit " + std::string(expected_unit), value->span);
            return std::nullopt;
        }
        return normalized;
    }

    std::optional<std::string> required_identifier(const CallExpr& call, std::string_view name) {
        const auto* value = named_argument(call, name);
        if (value == nullptr) {
            report("VNT-T008", "missing required argument '" + std::string(name) + "'");
            return std::nullopt;
        }
        const auto* identifier = std::get_if<IdentifierValue>(&value->data);
        if (identifier == nullptr) {
            report("VNT-T008", "argument '" + std::string(name) + "' must be an identifier", value->span);
            return std::nullopt;
        }
        return identifier->value;
    }

    std::optional<TypedValue> type_statement(const GraphStatement& statement) {
        const auto& call = statement.expression;
        switch (statement.kind) {
        case GraphStatement::Kind::Source:
            return type_oscillator(call, statement.span);
        case GraphStatement::Kind::Node:
            if (call.callee == "envelope") return type_envelope(call, statement.span);
            if (call.callee == "multiply") return type_multiply(call, statement.span);
            if (call.callee == "gain") return type_gain(call, statement.span);
            report("VNT-T009", "unsupported node operation: " + call.callee, call.span);
            return std::nullopt;
        case GraphStatement::Kind::Output:
            return type_quantize(call, statement.span);
        }
        return std::nullopt;
    }

    std::optional<TypedValue> type_oscillator(const CallExpr& call, SourceSpan span) {
        if (call.callee != "oscillator") {
            report("VNT-T009", "source declarations must use oscillator in the v1 subset", call.span);
            return std::nullopt;
        }
        if (!call.positional.empty() || !validate_named_arguments(call, {"frequency", "frames"})) return std::nullopt;
        const auto frequency = required_quantity(call, "frequency", "Hz", span);
        const auto frames = required_quantity(call, "frames", "", span);
        if (!frequency.has_value() || !frames.has_value()) return std::nullopt;
        if (frequency->value <= 0.0L || frequency->value >= static_cast<long double>(module_.sample_rate_hz) / 2.0L) {
            report("VNT-T010", "oscillator frequency must be positive and below the Nyquist frequency", call.span);
            return std::nullopt;
        }
        if (frames->value <= 0.0L || std::floor(frames->value) != frames->value) {
            report("VNT-T010", "oscillator frames must be a positive integer", call.span);
            return std::nullopt;
        }
        const auto limit = budget_integer("max_frames");
        if (!limit.has_value() || frames->value > static_cast<long double>(*limit)) {
            report("VNT-T010", "oscillator frame count exceeds max_frames", call.span);
            return std::nullopt;
        }
        AudioType audio{module_.sample_rate_hz, "f32", module_.channel_layout,
                        static_cast<std::uint64_t>(frames->value)};
        return TypedValue{audio};
    }

    std::optional<TypedValue> type_envelope(const CallExpr& call, SourceSpan span) {
        if (!call.positional.empty() || !validate_named_arguments(call, {"attack", "release"})) return std::nullopt;
        const auto attack = required_quantity(call, "attack", "ms", span);
        const auto release = required_quantity(call, "release", "ms", span);
        if (!attack.has_value() || !release.has_value()) return std::nullopt;
        if (attack->value < 0.0L || release->value < 0.0L || (attack->value + release->value) <= 0.0L) {
            report("VNT-T010", "envelope attack and release must be non-negative with a positive total", call.span);
            return std::nullopt;
        }
        return TypedValue{EnvelopeType{module_.sample_rate_hz, attack->value, release->value}};
    }

    std::optional<TypedValue> type_multiply(const CallExpr& call, SourceSpan span) {
        (void)span;
        if (call.positional.size() != 2u || !call.named.empty()) {
            report("VNT-T008", "multiply requires exactly two positional graph values", call.span);
            return std::nullopt;
        }
        const auto* left_name = std::get_if<IdentifierValue>(&call.positional[0].data);
        const auto* right_name = std::get_if<IdentifierValue>(&call.positional[1].data);
        if (left_name == nullptr || right_name == nullptr) {
            report("VNT-T008", "multiply arguments must reference declared graph values", call.span);
            return std::nullopt;
        }
        const auto left = typed_values_.find(left_name->value);
        const auto right = typed_values_.find(right_name->value);
        if (left == typed_values_.end() || right == typed_values_.end()) return std::nullopt;
        const auto* audio = std::get_if<AudioType>(&left->second.data);
        if (audio == nullptr) {
            report("VNT-T011", "multiply's first input must be an audio buffer", call.span);
            return std::nullopt;
        }
        if (const auto* envelope = std::get_if<EnvelopeType>(&right->second.data)) {
            if (envelope->sample_rate_hz != audio->sample_rate_hz) {
                report("VNT-T011", "multiply inputs must use the same sample rate", call.span);
                return std::nullopt;
            }
            const long double duration_ms = static_cast<long double>(audio->frames) * 1000.0L
                / static_cast<long double>(audio->sample_rate_hz);
            if (envelope->attack_ms + envelope->release_ms > duration_ms) {
                report("VNT-T011", "envelope attack plus release exceeds the input frame duration", call.span);
                return std::nullopt;
            }
            return TypedValue{*audio};
        }
        const auto* right_audio = std::get_if<AudioType>(&right->second.data);
        if (right_audio == nullptr || !same_audio_shape(*audio, *right_audio)) {
            report("VNT-T011", "multiply audio inputs must have identical rate, format, layout and frame count", call.span);
            return std::nullopt;
        }
        return TypedValue{*audio};
    }

    std::optional<TypedValue> type_gain(const CallExpr& call, SourceSpan span) {
        (void)span;
        if (call.positional.size() != 1u || !validate_named_arguments(call, {"db"})) {
            report("VNT-T008", "gain requires one audio input and a db argument", call.span);
            return std::nullopt;
        }
        const auto* input_name = std::get_if<IdentifierValue>(&call.positional.front().data);
        const auto db = required_quantity(call, "db", "dB", call.span);
        if (input_name == nullptr || !db.has_value()) {
            report("VNT-T008", "gain input must reference a graph value", call.span);
            return std::nullopt;
        }
        const auto input = typed_values_.find(input_name->value);
        if (input == typed_values_.end()) return std::nullopt;
        const auto* audio = std::get_if<AudioType>(&input->second.data);
        if (audio == nullptr) {
            report("VNT-T011", "gain input must be an audio buffer", call.span);
            return std::nullopt;
        }
        if (db->value < -120.0L || db->value > 24.0L) {
            report("VNT-T010", "gain must be in the supported -120 to +24 dB range", call.span);
            return std::nullopt;
        }
        return TypedValue{*audio};
    }

    std::optional<TypedValue> type_quantize(const CallExpr& call, SourceSpan span) {
        (void)span;
        if (call.positional.size() != 1u || !validate_named_arguments(call, {"format"})) {
            report("VNT-T008", "quantize requires one audio input and a format argument", call.span);
            return std::nullopt;
        }
        const auto* input_name = std::get_if<IdentifierValue>(&call.positional.front().data);
        const auto format = required_identifier(call, "format");
        if (input_name == nullptr || !format.has_value()) {
            report("VNT-T008", "quantize input must reference a graph value", call.span);
            return std::nullopt;
        }
        const auto input = typed_values_.find(input_name->value);
        if (input == typed_values_.end()) return std::nullopt;
        const auto* audio = std::get_if<AudioType>(&input->second.data);
        if (audio == nullptr) {
            report("VNT-T011", "quantize input must be an audio buffer", call.span);
            return std::nullopt;
        }
        if (*format != "pcm16" && *format != "pcm24" && *format != "f32" && *format != "f64") {
            report("VNT-T009", "quantize format is not supported", call.span);
            return std::nullopt;
        }
        auto output = *audio;
        output.sample_format = *format;
        if (output.sample_format != module_.sample_format) {
            report("VNT-T011", "quantize format must match the module output format", call.span);
            return std::nullopt;
        }

        const std::uint64_t bytes_per_sample = output.sample_format == "pcm16" ? 2u
            : output.sample_format == "pcm24" ? 3u
            : output.sample_format == "f32" ? 4u : 8u;
        const std::uint64_t channel_count = output.channel_layout == "mono" ? 1u : 2u;
        if (output.frames > std::numeric_limits<std::uint64_t>::max() / channel_count / bytes_per_sample) {
            report("VNT-T010", "output byte calculation overflows the v1 size range", call.span);
            return std::nullopt;
        }
        const auto output_bytes = output.frames * channel_count * bytes_per_sample;
        const auto output_budget = budget_bytes("output_bytes");
        if (output_budget.has_value() && output_bytes > *output_budget) {
            report("VNT-T010", "rendered output exceeds output_bytes", call.span);
            return std::nullopt;
        }
        if (output.frames > std::numeric_limits<std::uint64_t>::max() / channel_count / sizeof(float)) {
            report("VNT-T010", "working-set calculation overflows the v1 size range", call.span);
            return std::nullopt;
        }
        const auto minimum_working_set = output.frames * channel_count * sizeof(float);
        const auto working_set_budget = budget_bytes("working_set");
        if (working_set_budget.has_value() && minimum_working_set > *working_set_budget) {
            report("VNT-T010", "working_set cannot hold one intermediate float audio buffer", call.span);
            return std::nullopt;
        }
        return TypedValue{output};
    }

    static bool same_audio_shape(const AudioType& left, const AudioType& right) noexcept {
        return left.sample_rate_hz == right.sample_rate_hz
            && left.sample_format == right.sample_format
            && left.channel_layout == right.channel_layout
            && left.frames == right.frames;
    }

    void validate_exports() {
        std::unordered_set<std::string> exported_outputs;
        std::unordered_set<std::string> asset_names;
        for (const auto& declaration : module_.exports) {
            const auto output = symbols_.find(declaration.output_name);
            if (output == symbols_.end() || output->second->kind != GraphStatement::Kind::Output) {
                report("VNT-T012", "export must reference a declared output: " + declaration.output_name, declaration.span);
                continue;
            }
            if (!exported_outputs.insert(declaration.output_name).second) {
                report("VNT-T012", "output is exported more than once: " + declaration.output_name, declaration.span);
            }
            const auto& call = declaration.destination;
            if (call.callee != "local_asset" || !call.named.empty() || call.positional.size() != 1u) {
                report("VNT-T012", "export destination must be local_asset(\"relative-name\")", call.span);
                continue;
            }
            const auto* file_name = std::get_if<std::string>(&call.positional.front().data);
            if (file_name == nullptr || !safe_asset_name(*file_name)) {
                report("VNT-T012", "asset name must be a non-empty relative path without traversal", call.span);
                continue;
            }
            if (!asset_names.insert(*file_name).second) {
                report("VNT-T012", "two exports cannot publish to the same asset name", call.span);
            }
        }
        for (const auto& statement : module_.statements) {
            if (statement.kind == GraphStatement::Kind::Output && !exported_outputs.contains(statement.name)) {
                report("VNT-T012", "every output must be exported to an explicit local asset", statement.span);
            }
        }
    }

    static bool safe_asset_name(std::string_view value) noexcept {
        if (value.empty() || value.front() == '/' || value.front() == '\\' || value.find('\0') != std::string_view::npos
            || value.find('\\') != std::string_view::npos || value.find(':') != std::string_view::npos) return false;
        std::size_t begin = 0u;
        while (begin <= value.size()) {
            const auto end = value.find('/', begin);
            const auto part = value.substr(begin, end == std::string_view::npos ? value.size() - begin : end - begin);
            if (part.empty() || part == "." || part == "..") return false;
            if (end == std::string_view::npos) break;
            begin = end + 1u;
        }
        return true;
    }

    void validate_graph_consumption() {
        std::unordered_set<std::string> consumed;
        for (const auto& statement : module_.statements) {
            for (const auto& dependency : dependencies(statement)) consumed.insert(dependency);
        }
        for (const auto& statement : module_.statements) {
            if (statement.kind != GraphStatement::Kind::Output && !consumed.contains(statement.name)) {
                report("VNT-T013", "graph value is not consumed: " + statement.name, statement.span);
            }
        }
    }

    const Module& module_;
    std::unordered_map<std::string, const GraphStatement*> symbols_;
    std::unordered_map<std::string, Quantity> budget_values_;
    std::unordered_map<std::string, TypedValue> typed_values_;
    std::vector<std::string> order_;
    std::vector<Diagnostic> diagnostics_;
};

} // namespace

CheckResult check(const Module& module) {
    return TypeChecker(module).run();
}

} // namespace ventu::vnt
