#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace ventu::vnt {

inline constexpr std::string_view language_contract = "ventu.audio-graph/v1";
inline constexpr std::size_t maximum_source_bytes = 65'536u;
inline constexpr std::size_t maximum_token_count = 4'096u;

struct SourceSpan {
    std::size_t byte_begin = 0u;
    std::size_t byte_end = 0u;
    std::uint32_t line = 1u;
    std::uint32_t byte_column = 1u;
};

struct Diagnostic {
    std::string code;
    std::string message;
    SourceSpan span;
};

enum class TokenKind {
    Identifier, Number, String,
    LeftBrace, RightBrace, LeftParen, RightParen,
    Equal, Colon, Comma, Dot, Minus, Slash, Percent, End
};

struct Token {
    TokenKind kind = TokenKind::End;
    std::string text;
    SourceSpan span;
};

struct LexResult {
    std::vector<Token> tokens;
    std::vector<Diagnostic> diagnostics;
};

struct Quantity {
    long double value = 0.0L;
    std::string unit;
};

struct IdentifierValue {
    std::string value;
};

struct CallExpr;

struct Value {
    using NestedCall = std::shared_ptr<CallExpr>;
    std::variant<Quantity, bool, std::string, IdentifierValue, NestedCall> data;
    SourceSpan span;
};

struct CallArgument {
    std::string name;
    Value value;
    SourceSpan span;
};

struct CallExpr {
    std::string callee;
    std::vector<Value> positional;
    std::vector<CallArgument> named;
    SourceSpan span;
};

struct BudgetField {
    std::string name;
    std::string comparison;
    Quantity amount;
    SourceSpan span;
};

struct SeedDeclaration {
    std::string algorithm;
    std::uint64_t version = 0u;
    std::uint64_t value = 0u;
    SourceSpan span;
};

struct GraphStatement {
    enum class Kind { Source, Node, Output };
    Kind kind = Kind::Node;
    std::string name;
    CallExpr expression;
    SourceSpan span;
};

struct ExportDeclaration {
    std::string output_name;
    CallExpr destination;
    SourceSpan span;
};

struct Module {
    std::string project_name;
    std::string target;
    std::uint32_t sample_rate_hz = 0u;
    std::string sample_format;
    std::string channel_layout;
    std::vector<BudgetField> budgets;
    std::optional<SeedDeclaration> seed;
    std::string graph_name;
    std::vector<GraphStatement> statements;
    std::vector<ExportDeclaration> exports;
};

struct ParseResult {
    std::optional<Module> module;
    std::vector<Diagnostic> diagnostics;
    [[nodiscard]] bool success() const noexcept { return module.has_value() && diagnostics.empty(); }
};

struct CheckResult {
    std::vector<Diagnostic> diagnostics;
    std::vector<std::string> topological_order;
    [[nodiscard]] bool success() const noexcept { return diagnostics.empty(); }
};

struct CompileResult {
    std::optional<Module> module;
    std::vector<Diagnostic> diagnostics;
    std::vector<std::string> topological_order;
    [[nodiscard]] bool success() const noexcept { return module.has_value() && diagnostics.empty(); }
};

[[nodiscard]] LexResult tokenize(std::string_view source);
[[nodiscard]] ParseResult parse(std::string_view source);
[[nodiscard]] CheckResult check(const Module& module);
[[nodiscard]] CompileResult compile(std::string_view source);

} // namespace ventu::vnt
