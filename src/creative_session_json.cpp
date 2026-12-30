#include "creative_session.hpp"

#include <charconv>
#include <cstdint>
#include <initializer_list>
#include <limits>
#include <map>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

namespace ventu::session {
namespace {

constexpr std::size_t MaxJsonBytes = 1024u * 1024u;

struct JsonValue {
    enum class Kind { Object, Array, String, Number };
    Kind kind{Kind::String};
    std::string text;
    std::map<std::string, JsonValue> object;
    std::vector<JsonValue> array;
};

class JsonReader {
public:
    explicit JsonReader(std::string_view source) : source_(source) {}

    bool read(JsonValue& value, std::string& error) {
        if (source_.size() > MaxJsonBytes) {
            error = "creative session JSON exceeds the 1 MiB limit.";
            return false;
        }
        skipWhitespace();
        if (!readValue(value, 0u, error)) return false;
        skipWhitespace();
        if (position_ != source_.size()) {
            error = "creative session JSON contains trailing data.";
            return false;
        }
        return true;
    }

private:
    static constexpr std::size_t MaxDepth = 8u;
    static constexpr std::size_t MaxObjectFields = 16u;
    static constexpr std::size_t MaxArrayItems = MaxEvents + 1u;

    void skipWhitespace() {
        while (position_ < source_.size()) {
            const char ch = source_[position_];
            if (ch != ' ' && ch != '\t' && ch != '\r' && ch != '\n') break;
            ++position_;
        }
    }

    bool consume(char expected) {
        if (position_ >= source_.size() || source_[position_] != expected) return false;
        ++position_;
        return true;
    }

    bool readValue(JsonValue& value, std::size_t depth, std::string& error) {
        if (depth > MaxDepth) {
            error = "creative session JSON nesting is too deep.";
            return false;
        }
        skipWhitespace();
        if (position_ >= source_.size()) {
            error = "creative session JSON ended unexpectedly.";
            return false;
        }
        const char ch = source_[position_];
        if (ch == '{') return readObject(value, depth, error);
        if (ch == '[') return readArray(value, depth, error);
        if (ch == '"') {
            value = JsonValue{};
            value.kind = JsonValue::Kind::String;
            return readString(value.text, error);
        }
        if (ch >= '0' && ch <= '9') return readNumber(value, error);
        error = "creative session JSON contains an unsupported value type.";
        return false;
    }

    bool readObject(JsonValue& value, std::size_t depth, std::string& error) {
        value = JsonValue{};
        value.kind = JsonValue::Kind::Object;
        ++position_;
        skipWhitespace();
        if (consume('}')) return true;

        while (true) {
            if (value.object.size() >= MaxObjectFields) {
                error = "creative session JSON object contains too many fields.";
                return false;
            }
            skipWhitespace();
            if (position_ >= source_.size() || source_[position_] != '"') {
                error = "creative session JSON object key must be a string.";
                return false;
            }
            std::string key;
            if (!readString(key, error)) return false;
            skipWhitespace();
            if (!consume(':')) {
                error = "creative session JSON object is missing a colon.";
                return false;
            }
            JsonValue member;
            if (!readValue(member, depth + 1u, error)) return false;
            if (!value.object.emplace(std::move(key), std::move(member)).second) {
                error = "creative session JSON contains a duplicate object key.";
                return false;
            }
            skipWhitespace();
            if (consume('}')) return true;
            if (!consume(',')) {
                error = "creative session JSON object is missing a comma.";
                return false;
            }
        }
    }

    bool readArray(JsonValue& value, std::size_t depth, std::string& error) {
        value = JsonValue{};
        value.kind = JsonValue::Kind::Array;
        ++position_;
        skipWhitespace();
        if (consume(']')) return true;

        while (true) {
            if (value.array.size() >= MaxArrayItems) {
                error = "creative session JSON array exceeds the event limit.";
                return false;
            }
            JsonValue item;
            if (!readValue(item, depth + 1u, error)) return false;
            value.array.push_back(std::move(item));
            skipWhitespace();
            if (consume(']')) return true;
            if (!consume(',')) {
                error = "creative session JSON array is missing a comma.";
                return false;
            }
        }
    }

    bool readString(std::string& value, std::string& error) {
        value.clear();
        if (!consume('"')) {
            error = "creative session JSON string is malformed.";
            return false;
        }
        while (position_ < source_.size()) {
            const unsigned char ch = static_cast<unsigned char>(source_[position_++]);
            if (ch == static_cast<unsigned char>('"')) return true;
            if (ch < 0x20u) {
                error = "creative session JSON string contains an unescaped control character.";
                return false;
            }
            if (ch != static_cast<unsigned char>('\\')) {
                value.push_back(static_cast<char>(ch));
                continue;
            }
            if (position_ >= source_.size()) break;
            const char escaped = source_[position_++];
            switch (escaped) {
                case '"': value.push_back('"'); break;
                case '\\': value.push_back('\\'); break;
                case '/': value.push_back('/'); break;
                case 'b': value.push_back('\b'); break;
                case 'f': value.push_back('\f'); break;
                case 'n': value.push_back('\n'); break;
                case 'r': value.push_back('\r'); break;
                case 't': value.push_back('\t'); break;
                case 'u': {
                    if (source_.size() - position_ < 4u) {
                        error = "creative session JSON has a truncated Unicode escape.";
                        return false;
                    }
                    unsigned int codepoint = 0u;
                    for (unsigned int i = 0u; i < 4u; ++i) {
                        const char digit = source_[position_++];
                        codepoint <<= 4u;
                        if (digit >= '0' && digit <= '9') codepoint |= static_cast<unsigned int>(digit - '0');
                        else if (digit >= 'a' && digit <= 'f') codepoint |= static_cast<unsigned int>(digit - 'a' + 10);
                        else if (digit >= 'A' && digit <= 'F') codepoint |= static_cast<unsigned int>(digit - 'A' + 10);
                        else {
                            error = "creative session JSON contains an invalid Unicode escape.";
                            return false;
                        }
                    }
                    if (codepoint > 0x7fu) {
                        error = "creative session v1 identifiers and event values must remain ASCII.";
                        return false;
                    }
                    value.push_back(static_cast<char>(codepoint));
                    break;
                }
                default:
                    error = "creative session JSON contains an invalid string escape.";
                    return false;
            }
        }
        error = "creative session JSON contains an unterminated string.";
        return false;
    }

    bool readNumber(JsonValue& value, std::string& error) {
        const std::size_t start = position_;
        if (source_[position_] == '0') {
            ++position_;
            if (position_ < source_.size() && source_[position_] >= '0' &&
                source_[position_] <= '9') {
                error = "creative session JSON integers must not contain leading zeroes.";
                return false;
            }
        } else {
            while (position_ < source_.size() && source_[position_] >= '0' &&
                   source_[position_] <= '9') ++position_;
        }
        if (position_ < source_.size()) {
            const char next = source_[position_];
            if (next == '.' || next == 'e' || next == 'E' || next == '-') {
                error = "creative session v1 numeric fields must be unsigned integers.";
                return false;
            }
        }
        value = JsonValue{};
        value.kind = JsonValue::Kind::Number;
        value.text.assign(source_.substr(start, position_ - start));
        return true;
    }

    std::string_view source_;
    std::size_t position_{};
};

bool hasOnlyKeys(const JsonValue& value,
                 std::initializer_list<std::string_view> allowed,
                 std::string& error) {
    if (value.kind != JsonValue::Kind::Object) {
        error = "creative session JSON field must be an object.";
        return false;
    }
    for (const auto& entry : value.object) {
        bool found = false;
        for (const auto key : allowed) {
            if (entry.first == key) {
                found = true;
                break;
            }
        }
        if (!found) {
            error = "creative session JSON contains an unsupported field: " + entry.first;
            return false;
        }
    }
    return true;
}

const JsonValue* member(const JsonValue& object, std::string_view key) {
    const auto found = object.object.find(std::string(key));
    return found == object.object.end() ? nullptr : &found->second;
}

bool readStringField(const JsonValue& object, std::string_view key,
                     std::string& result, std::string& error) {
    const JsonValue* value = member(object, key);
    if (value == nullptr || value->kind != JsonValue::Kind::String) {
        error = "creative session field '" + std::string(key) + "' must be a string.";
        return false;
    }
    result = value->text;
    return true;
}

bool readUnsignedField(const JsonValue& object, std::string_view key,
                       std::uint64_t& result, std::string& error) {
    const JsonValue* value = member(object, key);
    if (value == nullptr || value->kind != JsonValue::Kind::Number) {
        error = "creative session field '" + std::string(key) + "' must be an unsigned integer.";
        return false;
    }
    const auto parsed = std::from_chars(value->text.data(),
                                        value->text.data() + value->text.size(), result);
    if (parsed.ec != std::errc{} || parsed.ptr != value->text.data() + value->text.size()) {
        error = "creative session field '" + std::string(key) + "' exceeds its numeric range.";
        return false;
    }
    return true;
}

bool readBoundedNumber(const JsonValue& object, std::string_view key,
                       std::uint64_t maximum, std::uint64_t& result,
                       std::string& error) {
    if (!readUnsignedField(object, key, result, error)) return false;
    if (result > maximum) {
        error = "creative session field '" + std::string(key) + "' is outside its numeric range.";
        return false;
    }
    return true;
}

} // namespace

bool fromCanonicalJson(const std::string& json, CreativeSession& session,
                       std::string& error) {
    error.clear();
    JsonValue root;
    JsonReader reader(json);
    if (!reader.read(root, error)) return false;
    if (!hasOnlyKeys(root, {"schema", "version", "session_id", "seed", "preset_id",
                            "preset_version", "sample_rate_hz", "bpm", "bars",
                            "variations", "swing_percent", "sources", "events"}, error)) {
        return false;
    }

    CreativeSession candidate;
    std::string schema;
    std::uint64_t version = 0u;
    std::uint64_t number = 0u;
    if (!readStringField(root, "schema", schema, error) ||
        !readUnsignedField(root, "version", version, error)) return false;
    if (schema != "ventusample.creative-session.v1" || version != 1u) {
        error = "unsupported creative session schema or version; expected ventusample.creative-session.v1 version 1.";
        return false;
    }
    if (!readStringField(root, "session_id", candidate.sessionId, error) ||
        !readUnsignedField(root, "seed", candidate.seed, error) ||
        !readStringField(root, "preset_id", candidate.presetId, error) ||
        !readStringField(root, "preset_version", candidate.presetVersion, error)) return false;

    if (!readBoundedNumber(root, "sample_rate_hz",
                           std::numeric_limits<std::uint32_t>::max(), number, error)) return false;
    candidate.sampleRate = static_cast<std::uint32_t>(number);
    if (!readBoundedNumber(root, "bpm", std::numeric_limits<std::uint16_t>::max(),
                           number, error)) return false;
    candidate.bpm = static_cast<std::uint16_t>(number);
    if (!readBoundedNumber(root, "bars", std::numeric_limits<std::uint8_t>::max(),
                           number, error)) return false;
    candidate.bars = static_cast<std::uint8_t>(number);
    if (!readBoundedNumber(root, "variations", std::numeric_limits<std::uint8_t>::max(),
                           number, error)) return false;
    candidate.variations = static_cast<std::uint8_t>(number);
    if (!readBoundedNumber(root, "swing_percent", std::numeric_limits<std::uint8_t>::max(),
                           number, error)) return false;
    candidate.swingPercent = static_cast<std::uint8_t>(number);

    const JsonValue* sources = member(root, "sources");
    if (sources == nullptr || sources->kind != JsonValue::Kind::Array ||
        sources->array.size() > MaxSources) {
        error = "creative session sources must be an array containing at most 64 entries.";
        return false;
    }
    candidate.sources.reserve(sources->array.size());
    for (const auto& item : sources->array) {
        if (!hasOnlyKeys(item, {"asset_id", "sha256", "license_id"}, error)) return false;
        SourceAsset source;
        if (!readStringField(item, "asset_id", source.assetId, error) ||
            !readStringField(item, "sha256", source.sha256, error) ||
            !readStringField(item, "license_id", source.licenseId, error)) return false;
        candidate.sources.push_back(std::move(source));
    }

    const JsonValue* events = member(root, "events");
    if (events == nullptr || events->kind != JsonValue::Kind::Array ||
        events->array.size() > MaxEvents) {
        error = "creative session events must be an array containing at most 2048 entries.";
        return false;
    }
    candidate.events.reserve(events->array.size());
    for (const auto& item : events->array) {
        if (!hasOnlyKeys(item, {"sequence", "kind", "target", "value"}, error)) return false;
        SessionEvent event;
        if (!readUnsignedField(item, "sequence", event.sequence, error) ||
            !readStringField(item, "kind", event.kind, error) ||
            !readStringField(item, "target", event.target, error) ||
            !readStringField(item, "value", event.value, error)) return false;
        candidate.events.push_back(std::move(event));
    }

    if (!validate(candidate, error)) return false;
    session = std::move(candidate);
    return true;
}

} // namespace ventu::session
