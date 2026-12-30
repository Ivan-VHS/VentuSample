#include "vnt_frontend.hpp"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <limits>
#include <string>
#include <string_view>
#include <utility>

namespace ventu::vnt {
namespace {

bool is_unit(std::string_view value) noexcept {
    return value == "Hz" || value == "kHz" || value == "ms" || value == "s"
        || value == "dB" || value == "dBFS" || value == "frames"
        || value == "bytes" || value == "MiB" || value == "%";
}

class ParseFailure final {};

class Parser {
public:
    explicit Parser(const std::vector<Token>& tokens) : tokens_(tokens) {}

    ParseResult run() {
        try {
            Module module = parse_module();
            return {std::move(module), std::move(diagnostics_)};
        } catch (const ParseFailure&) {
            return {std::nullopt, std::move(diagnostics_)};
        }
    }

private:
    [[nodiscard]] const Token& current() const noexcept { return tokens_[position_]; }
    [[nodiscard]] const Token& lookahead(std::size_t distance = 1u) const noexcept {
        const auto index = std::min(position_ + distance, tokens_.size() - 1u);
        return tokens_[index];
    }
    bool match(TokenKind kind) noexcept {
        if (current().kind != kind) return false;
        ++position_;
        return true;
    }
    bool match_word(std::string_view word) noexcept {
        if (current().kind != TokenKind::Identifier || current().text != word) return false;
        ++position_;
        return true;
    }
    void fail(std::string message, std::string code = "VNT-P001") {
        diagnostics_.push_back({std::move(code), std::move(message), current().span});
        throw ParseFailure{};
    }
    void expect(TokenKind kind, std::string_view description) {
        if (!match(kind)) fail("expected " + std::string(description));
    }
    void expect_word(std::string_view word) {
        if (!match_word(word)) fail("expected '" + std::string(word) + "'");
    }
    std::string identifier(std::string_view description = "identifier") {
        if (current().kind != TokenKind::Identifier) fail("expected " + std::string(description));
        std::string value = current().text;
        ++position_;
        return value;
    }

    Module parse_module() {
        Module module;
        expect_word("project");
        module.project_name = qualified_name();
        expect_word("language");
        parse_language_version();
        expect_word("target");
        module.target = identifier("target profile");
        expect_word("clock");
        expect_word("sample_rate");
        const auto clock = quantity();
        if (clock.unit != "Hz" || !is_integer(clock.value) || clock.value <= 0.0L
            || clock.value > static_cast<long double>(std::numeric_limits<std::uint32_t>::max())) {
            fail("sample_rate must be a positive integer quantity in Hz", "VNT-P003");
        }
        module.sample_rate_hz = static_cast<std::uint32_t>(clock.value);
        expect_word("format");
        module.sample_format = identifier("sample format");
        module.channel_layout = identifier("channel layout");
        module.budgets = budget_block();
        if (current().kind == TokenKind::Identifier && current().text == "seed") {
            module.seed = seed_declaration();
        }
        expect_word("graph");
        module.graph_name = identifier("graph name");
        expect(TokenKind::LeftBrace, "'{'");
        while (current().kind != TokenKind::RightBrace && current().kind != TokenKind::End) {
            if (is_word("source")) {
                module.statements.push_back(graph_statement(GraphStatement::Kind::Source));
            } else if (is_word("node")) {
                module.statements.push_back(graph_statement(GraphStatement::Kind::Node));
            } else if (is_word("output")) {
                module.statements.push_back(graph_statement(GraphStatement::Kind::Output));
            } else if (is_word("export")) {
                module.exports.push_back(export_declaration());
            } else {
                fail("expected source, node, output or export declaration", "VNT-P002");
            }
        }
        expect(TokenKind::RightBrace, "'}'");
        // Accept both the published graph-scoped example and the original EBNF placement.
        while (current().kind != TokenKind::End) {
            if (!is_word("export")) fail("unexpected declaration after graph", "VNT-P002");
            module.exports.push_back(export_declaration());
        }
        return module;
    }

    [[nodiscard]] bool is_word(std::string_view word) const noexcept {
        return current().kind == TokenKind::Identifier && current().text == word;
    }

    [[nodiscard]] static bool is_integer(long double value) noexcept {
        return std::isfinite(value) && std::floor(value) == value;
    }

    std::string qualified_name() {
        std::string name = identifier("project identifier");
        while (match(TokenKind::Dot)) {
            name.push_back('.');
            name += identifier("qualified project identifier");
        }
        return name;
    }

    void parse_language_version() {
        expect_word("ventu");
        expect(TokenKind::Dot, "'.'");
        expect_word("audio");
        expect(TokenKind::Minus, "'-'");
        expect_word("graph");
        expect(TokenKind::Slash, "'/'");
        expect_word("v1");
    }

    Quantity quantity() {
        const bool negative = match(TokenKind::Minus);
        if (current().kind != TokenKind::Number) fail("expected decimal number");
        const auto token = current();
        ++position_;
        long double parsed = 0.0L;
        const auto conversion = std::from_chars(token.text.data(), token.text.data() + token.text.size(), parsed, std::chars_format::fixed);
        if (conversion.ec != std::errc{} || conversion.ptr != token.text.data() + token.text.size() || !std::isfinite(parsed)) {
            fail("numeric literal is outside the supported finite decimal range", "VNT-P003");
        }
        long double value = parsed;
        if (negative) value = -value;
        std::string unit;
        if (current().kind == TokenKind::Percent) {
            unit = "%";
            ++position_;
        } else if (current().kind == TokenKind::Identifier && is_unit(current().text)) {
            unit = current().text;
            ++position_;
        }
        return {value, std::move(unit)};
    }

    std::vector<BudgetField> budget_block() {
        expect_word("budget");
        expect(TokenKind::LeftBrace, "'{'");
        std::vector<BudgetField> fields;
        while (current().kind != TokenKind::RightBrace && current().kind != TokenKind::End) {
            BudgetField field;
            field.span = current().span;
            field.name = identifier("budget field");
            field.comparison = identifier("budget comparison");
            if (field.comparison != "at_most" && field.comparison != "less_than" && field.comparison != "equals") {
                fail("budget comparison must be at_most, less_than or equals", "VNT-P003");
            }
            field.amount = quantity();
            fields.push_back(std::move(field));
        }
        expect(TokenKind::RightBrace, "'}'");
        return fields;
    }

    SeedDeclaration seed_declaration() {
        SeedDeclaration seed;
        seed.span = current().span;
        expect_word("seed");
        expect_word("algorithm");
        seed.algorithm = identifier("seed algorithm");
        expect_word("version");
        const auto version = quantity();
        expect_word("value");
        const auto value = quantity();
        if (!version.unit.empty() || !value.unit.empty() || version.value < 0.0L || value.value < 0.0L
            || !is_integer(version.value) || !is_integer(value.value)
            || version.value > static_cast<long double>(std::numeric_limits<std::uint64_t>::max())
            || value.value > static_cast<long double>(std::numeric_limits<std::uint64_t>::max())) {
            fail("seed version and value must be non-negative unsigned decimal integers", "VNT-P003");
        }
        seed.version = static_cast<std::uint64_t>(version.value);
        seed.value = static_cast<std::uint64_t>(value.value);
        return seed;
    }

    GraphStatement graph_statement(GraphStatement::Kind kind) {
        GraphStatement statement;
        statement.kind = kind;
        statement.span = current().span;
        if (kind == GraphStatement::Kind::Source) expect_word("source");
        if (kind == GraphStatement::Kind::Node) expect_word("node");
        if (kind == GraphStatement::Kind::Output) expect_word("output");
        statement.name = identifier("graph value name");
        expect(TokenKind::Equal, "'='");
        statement.expression = call_expression();
        return statement;
    }

    ExportDeclaration export_declaration() {
        ExportDeclaration declaration;
        declaration.span = current().span;
        expect_word("export");
        declaration.output_name = identifier("exported output name");
        expect_word("as");
        declaration.destination = call_expression();
        return declaration;
    }

    CallExpr call_expression() {
        CallExpr call;
        call.span = current().span;
        call.callee = identifier("function name");
        expect(TokenKind::LeftParen, "'('");
        bool named_seen = false;
        while (current().kind != TokenKind::RightParen && current().kind != TokenKind::End) {
            if (current().kind == TokenKind::Identifier && lookahead().kind == TokenKind::Colon) {
                named_seen = true;
                CallArgument argument;
                argument.span = current().span;
                argument.name = identifier("argument name");
                expect(TokenKind::Colon, "':'");
                argument.value = value();
                call.named.push_back(std::move(argument));
            } else {
                if (named_seen) fail("positional arguments must precede named arguments", "VNT-P004");
                call.positional.push_back(value());
            }
            if (!match(TokenKind::Comma)) break;
        }
        expect(TokenKind::RightParen, "')'");
        call.span.byte_end = tokens_[position_ - 1u].span.byte_end;
        return call;
    }

    Value value() {
        Value result;
        result.span = current().span;
        if (current().kind == TokenKind::Number || current().kind == TokenKind::Minus) {
            result.data = quantity();
            result.span.byte_end = tokens_[position_ - 1u].span.byte_end;
            return result;
        }
        if (current().kind == TokenKind::String) {
            result.data = current().text;
            result.span.byte_end = current().span.byte_end;
            ++position_;
            return result;
        }
        if (current().kind != TokenKind::Identifier) fail("expected quantity, boolean, string, identifier or call expression");
        if (is_word("true") || is_word("false")) {
            result.data = is_word("true");
            result.span.byte_end = current().span.byte_end;
            ++position_;
            return result;
        }
        if (lookahead().kind == TokenKind::LeftParen) {
            auto nested = std::make_shared<CallExpr>(call_expression());
            result.span = nested->span;
            result.data = std::move(nested);
            return result;
        }
        result.data = IdentifierValue{identifier()};
        result.span.byte_end = tokens_[position_ - 1u].span.byte_end;
        return result;
    }

    const std::vector<Token>& tokens_;
    std::size_t position_ = 0u;
    std::vector<Diagnostic> diagnostics_;
};

} // namespace

ParseResult parse(std::string_view source) {
    auto lexed = tokenize(source);
    if (!lexed.diagnostics.empty()) return {std::nullopt, std::move(lexed.diagnostics)};
    return Parser(lexed.tokens).run();
}

} // namespace ventu::vnt
