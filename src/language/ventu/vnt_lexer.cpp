#include "vnt_frontend.hpp"

#include <cstdint>
#include <string>
#include <string_view>
#include <utility>

namespace ventu::vnt {
namespace {

bool is_ascii_letter(char value) noexcept {
    return (value >= 'a' && value <= 'z') || (value >= 'A' && value <= 'Z');
}

bool is_identifier_start(char value) noexcept {
    return is_ascii_letter(value) || value == '_';
}

bool is_identifier_continue(char value) noexcept {
    return is_identifier_start(value) || (value >= '0' && value <= '9');
}

bool valid_utf8(std::string_view value) noexcept {
    std::size_t index = 0u;
    while (index < value.size()) {
        const auto first = static_cast<unsigned char>(value[index]);
        if (first <= 0x7fu) {
            ++index;
            continue;
        }

        std::size_t continuation_count = 0u;
        std::uint32_t code_point = 0u;
        if (first >= 0xc2u && first <= 0xdfu) {
            continuation_count = 1u;
            code_point = first & 0x1fu;
        } else if (first >= 0xe0u && first <= 0xefu) {
            continuation_count = 2u;
            code_point = first & 0x0fu;
        } else if (first >= 0xf0u && first <= 0xf4u) {
            continuation_count = 3u;
            code_point = first & 0x07u;
        } else {
            return false;
        }

        if (index + continuation_count >= value.size()) {
            return false;
        }
        for (std::size_t offset = 1u; offset <= continuation_count; ++offset) {
            const auto next = static_cast<unsigned char>(value[index + offset]);
            if ((next & 0xc0u) != 0x80u) {
                return false;
            }
            code_point = (code_point << 6u) | (next & 0x3fu);
        }
        if ((continuation_count == 2u && code_point < 0x800u)
            || (continuation_count == 3u && code_point < 0x10000u)
            || (code_point >= 0xd800u && code_point <= 0xdfffu)
            || code_point > 0x10ffffu) {
            return false;
        }
        index += continuation_count + 1u;
    }
    return true;
}

class Lexer {
public:
    explicit Lexer(std::string_view source) : source_(source) {}

    LexResult run() {
        if (source_.size() > maximum_source_bytes) {
            diagnostics_.push_back({"VNT-L005", "source exceeds the 65,536-byte limit", {0u, source_.size(), 1u, 1u}});
            tokens_.push_back({TokenKind::End, {}, {0u, 0u, 1u, 1u}});
            return {std::move(tokens_), std::move(diagnostics_)};
        }

        while (!at_end()) {
            skip_trivia();
            if (at_end()) {
                break;
            }
            const auto start = position();
            const char current = peek();
            if (is_identifier_start(current)) {
                lex_identifier(start);
            } else if (current >= '0' && current <= '9') {
                lex_number(start);
            } else if (current == '"') {
                lex_string(start);
            } else if (!lex_punctuation(start)) {
                diagnostics_.push_back({
                    "VNT-L001",
                    "unexpected character; syntax tokens must use ASCII",
                    span_from(start)
                });
                advance();
            }
            if (tokens_.size() > maximum_token_count) {
                diagnostics_.push_back({"VNT-L006", "token count exceeds the 4,096-token limit", span_from(start)});
                break;
            }
        }

        const auto end = position();
        tokens_.push_back({TokenKind::End, {}, {end.offset, end.offset, end.line, end.column}});
        return {std::move(tokens_), std::move(diagnostics_)};
    }

private:
    struct Position {
        std::size_t offset;
        std::uint32_t line;
        std::uint32_t column;
    };

    [[nodiscard]] bool at_end() const noexcept { return offset_ >= source_.size(); }
    [[nodiscard]] char peek(std::size_t lookahead = 0u) const noexcept {
        const auto index = offset_ + lookahead;
        return index < source_.size() ? source_[index] : '\0';
    }
    [[nodiscard]] Position position() const noexcept { return {offset_, line_, column_}; }

    void advance() noexcept {
        if (at_end()) return;
        if (source_[offset_] == '\n') {
            ++line_;
            column_ = 1u;
        } else {
            ++column_;
        }
        ++offset_;
    }

    [[nodiscard]] SourceSpan span_from(Position start) const noexcept {
        return {start.offset, offset_, start.line, start.column};
    }

    void skip_trivia() {
        while (!at_end()) {
            const auto current = static_cast<unsigned char>(peek());
            if (current == ' ' || current == '\t' || current == '\r' || current == '\n' || current == '\f') {
                advance();
                continue;
            }
            if (peek() == '#') {
                const auto comment_start = position();
                const auto text_begin = offset_ + 1u;
                advance();
                while (!at_end() && peek() != '\n') advance();
                if (!valid_utf8(source_.substr(text_begin, offset_ - text_begin))) {
                    diagnostics_.push_back({"VNT-L004", "comment text is not valid UTF-8", span_from(comment_start)});
                }
                continue;
            }
            break;
        }
    }

    void lex_identifier(Position start) {
        const auto begin = offset_;
        while (is_identifier_continue(peek())) advance();
        tokens_.push_back({TokenKind::Identifier, std::string(source_.substr(begin, offset_ - begin)), span_from(start)});
    }

    void lex_number(Position start) {
        const auto begin = offset_;
        while (peek() >= '0' && peek() <= '9') advance();
        if (peek() == '.' && peek(1u) >= '0' && peek(1u) <= '9') {
            advance();
            while (peek() >= '0' && peek() <= '9') advance();
        }
        tokens_.push_back({TokenKind::Number, std::string(source_.substr(begin, offset_ - begin)), span_from(start)});
    }

    void lex_string(Position start) {
        advance();
        std::string decoded;
        bool closed = false;
        while (!at_end()) {
            const char current = peek();
            if (current == '"') {
                advance();
                closed = true;
                break;
            }
            if (current == '\n' || current == '\r') {
                diagnostics_.push_back({"VNT-L002", "string literals cannot contain raw line breaks", span_from(start)});
                break;
            }
            if (current == '\0') {
                diagnostics_.push_back({"VNT-L004", "NUL bytes are not allowed in string literals", span_from(start)});
                advance();
                continue;
            }
            if (current == '\\') {
                advance();
                if (at_end()) break;
                const char escaped = peek();
                switch (escaped) {
                case '"': decoded.push_back('"'); break;
                case '\\': decoded.push_back('\\'); break;
                case 'n': decoded.push_back('\n'); break;
                case 'r': decoded.push_back('\r'); break;
                case 't': decoded.push_back('\t'); break;
                default:
                    diagnostics_.push_back({"VNT-L003", "unsupported string escape; use \", \\\\, \\n, \\r or \\t", span_from(start)});
                    advance();
                    continue;
                }
                advance();
                continue;
            }
            decoded.push_back(current);
            advance();
        }
        if (!closed) {
            if (diagnostics_.empty() || diagnostics_.back().code != "VNT-L002") {
                diagnostics_.push_back({"VNT-L002", "unterminated string literal", span_from(start)});
            }
            return;
        }
        if (!valid_utf8(decoded)) {
            diagnostics_.push_back({"VNT-L004", "string literal is not valid UTF-8", span_from(start)});
            return;
        }
        tokens_.push_back({TokenKind::String, std::move(decoded), span_from(start)});
    }

    bool lex_punctuation(Position start) {
        TokenKind kind{};
        switch (peek()) {
        case '{': kind = TokenKind::LeftBrace; break;
        case '}': kind = TokenKind::RightBrace; break;
        case '(': kind = TokenKind::LeftParen; break;
        case ')': kind = TokenKind::RightParen; break;
        case '=': kind = TokenKind::Equal; break;
        case ':': kind = TokenKind::Colon; break;
        case ',': kind = TokenKind::Comma; break;
        case '.': kind = TokenKind::Dot; break;
        case '-': kind = TokenKind::Minus; break;
        case '/': kind = TokenKind::Slash; break;
        case '%': kind = TokenKind::Percent; break;
        default: return false;
        }
        const std::string text(1u, peek());
        advance();
        tokens_.push_back({kind, text, span_from(start)});
        return true;
    }

    std::string_view source_;
    std::size_t offset_ = 0u;
    std::uint32_t line_ = 1u;
    std::uint32_t column_ = 1u;
    std::vector<Token> tokens_;
    std::vector<Diagnostic> diagnostics_;
};

} // namespace

LexResult tokenize(std::string_view source) {
    return Lexer(source).run();
}

} // namespace ventu::vnt
