#include "../language/ventu/vnt_frontend.hpp"

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <string>
#include <string_view>

namespace {

constexpr std::string_view valid_source = R"VNT(project dak.notification_pack
language ventu.audio-graph/v1
target offline_render
clock sample_rate 48000 Hz
format pcm16 stereo

budget {
  input_bytes at_most 16 MiB
  output_bytes at_most 32 MiB
  max_frames at_most 960000
  working_set at_most 64 MiB
  max_nodes at_most 64
  max_parallel_branches at_most 4
}

seed algorithm splitmix64 version 1 value 42

graph notification {
  source tone = oscillator(frequency: 880 Hz, frames: 9600)
  node env = envelope(attack: 8 ms, release: 120 ms)
  node shape = multiply(tone, env)
  node gain = gain(shape, db: -12 dB)
  output pcm = quantize(gain, format: pcm16)
  export pcm as local_asset("notification.wav")
}
)VNT";

[[noreturn]] void fail(const char* message) {
    std::cerr << "FAILED: " << message << '\n';
    std::exit(EXIT_FAILURE);
}

void require(bool condition, const char* message) {
    if (!condition) fail(message);
}

bool has_code(const std::vector<ventu::vnt::Diagnostic>& diagnostics, std::string_view code) {
    return std::any_of(diagnostics.begin(), diagnostics.end(), [code](const auto& diagnostic) {
        return diagnostic.code == code;
    });
}

void test_documented_module_parses_and_type_checks() {
    const auto parsed = ventu::vnt::parse(valid_source);
    require(parsed.success(), "documented notification graph must parse");
    require(parsed.module->project_name == "dak.notification_pack", "qualified project identity must be preserved");
    require(parsed.module->sample_rate_hz == 48000u, "clock must retain integer Hz");
    require(parsed.module->statements.size() == 5u, "graph must retain all declarations");
    require(parsed.module->exports.size() == 1u, "graph-scoped export must be retained");

    const auto checked = ventu::vnt::check(*parsed.module);
    require(checked.success(), "documented graph must pass the typed offline subset");
    require(checked.topological_order.size() == 5u, "every graph value must have a stable topological position");
    require(checked.topological_order.back() == "pcm", "consumer nodes must follow their dependencies");

    const auto compiled = ventu::vnt::compile(valid_source);
    require(compiled.success(), "compile must combine parsing and graph checking");
}

void test_source_spans_count_utf8_bytes() {
    const std::string source = "# привет\nproject dak.pack\nlanguage ventu.audio-graph/v1\n";
    const auto lexed = ventu::vnt::tokenize(source);
    require(lexed.diagnostics.empty(), "UTF-8 comments must be accepted");
    const auto project = std::find_if(lexed.tokens.begin(), lexed.tokens.end(), [](const auto& token) {
        return token.text == "project";
    });
    require(project != lexed.tokens.end(), "project keyword must be tokenized");
    require(project->span.byte_begin == source.find("project"), "source span must point to the exact byte offset");
    require(project->span.line == 2u && project->span.byte_column == 1u, "source span must preserve line and byte column");
}

void test_non_ascii_syntax_is_rejected_but_string_text_is_allowed() {
    const std::string invalid = "project dak.пак\n";
    const auto lexed = ventu::vnt::tokenize(invalid);
    require(has_code(lexed.diagnostics, "VNT-L001"), "non-ASCII syntax must be rejected without normalization");

    std::string localized(valid_source);
    const auto marker = localized.find("notification.wav");
    localized.replace(marker, std::string("notification.wav").size(), "уведомление.wav");
    const auto parsed = ventu::vnt::parse(localized);
    require(parsed.success(), "valid UTF-8 string content must remain available to local asset labels");
}

void test_nyquist_and_frame_budget_are_checked() {
    std::string nyquist(valid_source);
    const auto frequency = nyquist.find("880 Hz");
    nyquist.replace(frequency, 6u, "24000 Hz");
    const auto frequency_result = ventu::vnt::compile(nyquist);
    require(!frequency_result.success() && has_code(frequency_result.diagnostics, "VNT-T010"),
            "frequency at Nyquist must be rejected");

    std::string oversized(valid_source);
    const auto frames = oversized.find("frames: 9600");
    oversized.replace(frames, std::string("frames: 9600").size(), "frames: 960001");
    const auto frame_result = ventu::vnt::compile(oversized);
    require(!frame_result.success() && has_code(frame_result.diagnostics, "VNT-T010"),
            "oscillator frames beyond max_frames must be rejected");
}

void test_unknown_references_and_cycles_are_rejected() {
    std::string unknown(valid_source);
    const auto reference = unknown.find("multiply(tone, env)");
    unknown.replace(reference, std::string("multiply(tone, env)").size(), "multiply(missing, env)");
    const auto unknown_result = ventu::vnt::compile(unknown);
    require(!unknown_result.success() && has_code(unknown_result.diagnostics, "VNT-T007"),
            "unknown graph references must be rejected");

    std::string cycle(valid_source);
    const auto body = cycle.find("node shape = multiply(tone, env)");
    cycle.replace(body, std::string("node shape = multiply(tone, env)").size(),
                  "node shape = multiply(gain, env)");
    const auto cycle_result = ventu::vnt::compile(cycle);
    require(!cycle_result.success() && has_code(cycle_result.diagnostics, "VNT-T006"),
            "cyclic graph dependencies must be rejected");
}

void test_output_format_and_export_path_are_checked() {
    std::string format_mismatch(valid_source);
    const auto format = format_mismatch.find("format: pcm16");
    format_mismatch.replace(format, std::string("format: pcm16").size(), "format: pcm24");
    const auto format_result = ventu::vnt::compile(format_mismatch);
    require(!format_result.success() && has_code(format_result.diagnostics, "VNT-T011"),
            "quantize format must agree with the module output format");

    std::string traversal(valid_source);
    const auto asset = traversal.find("notification.wav");
    traversal.replace(asset, std::string("notification.wav").size(), "../outside.wav");
    const auto path_result = ventu::vnt::compile(traversal);
    require(!path_result.success() && has_code(path_result.diagnostics, "VNT-T012"),
            "export paths must reject traversal components");
}

void test_frontend_does_not_claim_realtime_or_audio_execution() {
    std::string realtime(valid_source);
    const auto target = realtime.find("offline_render");
    realtime.replace(target, std::string("offline_render").size(), "realtime_service");
    const auto result = ventu::vnt::compile(realtime);
    require(!result.success() && has_code(result.diagnostics, "VNT-T001"),
            "the initial frontend must reject the unimplemented realtime target");
}

void test_unknown_nodes_and_unit_mismatches_are_rejected() {
    std::string unknown_node(valid_source);
    const auto operation = unknown_node.find("oscillator(");
    unknown_node.replace(operation, std::string("oscillator").size(), "mystery_source");
    const auto node_result = ventu::vnt::compile(unknown_node);
    require(!node_result.success() && has_code(node_result.diagnostics, "VNT-T009"),
            "unknown DSP source operations must fail closed");

    std::string wrong_unit(valid_source);
    const auto frequency = wrong_unit.find("880 Hz");
    wrong_unit.replace(frequency, 6u, "880 ms");
    const auto unit_result = ventu::vnt::compile(wrong_unit);
    require(!unit_result.success() && has_code(unit_result.diagnostics, "VNT-T008"),
            "frequency parameters must reject time units");
}

void test_budget_fields_are_unique_and_known() {
    std::string duplicate(valid_source);
    const auto end = duplicate.find("max_parallel_branches at_most 4");
    duplicate.insert(end, "max_nodes at_most 64\n  ");
    const auto duplicate_result = ventu::vnt::compile(duplicate);
    require(!duplicate_result.success() && has_code(duplicate_result.diagnostics, "VNT-T003"),
            "duplicate budget keys must be rejected");

    std::string unknown(valid_source);
    const auto output = unknown.find("output_bytes at_most 32 MiB");
    unknown.replace(output, std::string("output_bytes").size(), "mystery_limit");
    const auto unknown_result = ventu::vnt::compile(unknown);
    require(!unknown_result.success() && has_code(unknown_result.diagnostics, "VNT-T004"),
            "unknown budget fields must be rejected");
}

void test_string_and_comment_utf8_boundaries_are_checked() {
    std::string invalid_string(valid_source);
    const auto asset = invalid_string.find("notification.wav");
    invalid_string.replace(asset, std::string("notification.wav").size(), std::string("bad\xc0\xaf", 5u));
    const auto string_result = ventu::vnt::tokenize(invalid_string);
    require(has_code(string_result.diagnostics, "VNT-L004"), "invalid UTF-8 in strings must be rejected");

    const std::string invalid_comment = std::string("# bad\xc0\xaf\nproject a.b", 18u);
    const auto comment_result = ventu::vnt::tokenize(invalid_comment);
    require(has_code(comment_result.diagnostics, "VNT-L004"), "invalid UTF-8 in comments must be rejected");
}

void test_decimal_overflow_and_exponent_notation_are_rejected() {
    std::string overflow(valid_source);
    const auto rate = overflow.find("48000 Hz");
    overflow.replace(rate, 8u, "999999999999999999999999999999999999999999 Hz");
    const auto overflow_result = ventu::vnt::parse(overflow);
    require(!overflow_result.success() && has_code(overflow_result.diagnostics, "VNT-P003"),
            "out-of-range decimal literals must be rejected");

    std::string exponent(valid_source);
    const auto frequency = exponent.find("880 Hz");
    exponent.replace(frequency, 6u, "8.8e2 Hz");
    const auto exponent_result = ventu::vnt::parse(exponent);
    require(!exponent_result.success(), "exponent notation is outside the frozen decimal grammar");
}

void test_equivalent_frequency_and_time_units_normalize() {
    std::string source(valid_source);
    source.replace(source.find("880 Hz"), 6u, "0.88 kHz");
    source.replace(source.find("8 ms"), 4u, "0.008 s");
    const auto result = ventu::vnt::compile(source);
    require(result.success(), "kHz and seconds must normalize to the canonical frequency/time units");
}

void test_output_and_working_set_budgets_are_enforced() {
    std::string output_too_small(valid_source);
    const auto output_budget = output_too_small.find("output_bytes at_most 32 MiB");
    output_too_small.replace(output_budget, std::string("output_bytes at_most 32 MiB").size(),
                             "output_bytes at_most 1 bytes");
    const auto output_result = ventu::vnt::compile(output_too_small);
    require(!output_result.success() && has_code(output_result.diagnostics, "VNT-T010"),
            "PCM output byte budget must cover the rendered output");

    std::string working_set_too_small(valid_source);
    const auto working_set = working_set_too_small.find("working_set at_most 64 MiB");
    working_set_too_small.replace(working_set, std::string("working_set at_most 64 MiB").size(),
                                  "working_set at_most 1 bytes");
    const auto memory_result = ventu::vnt::compile(working_set_too_small);
    require(!memory_result.success() && has_code(memory_result.diagnostics, "VNT-T010"),
            "working-set budget must cover at least one intermediate float audio buffer");
}

void test_percent_unit_is_tokenized_without_becoming_a_syntax_token() {
    const auto lexed = ventu::vnt::tokenize("budget { width at_most 50% }");
    require(lexed.diagnostics.empty(), "percent is a supported quantity unit");
}

void test_source_and_token_limits_are_bounded() {
    const std::string oversized(ventu::vnt::maximum_source_bytes + 1u, ' ');
    const auto lexed = ventu::vnt::tokenize(oversized);
    require(has_code(lexed.diagnostics, "VNT-L005"), "source beyond the byte limit must be rejected");
}

} // namespace

int main() {
    test_documented_module_parses_and_type_checks();
    test_source_spans_count_utf8_bytes();
    test_non_ascii_syntax_is_rejected_but_string_text_is_allowed();
    test_nyquist_and_frame_budget_are_checked();
    test_unknown_references_and_cycles_are_rejected();
    test_output_format_and_export_path_are_checked();
    test_frontend_does_not_claim_realtime_or_audio_execution();
    test_unknown_nodes_and_unit_mismatches_are_rejected();
    test_budget_fields_are_unique_and_known();
    test_string_and_comment_utf8_boundaries_are_checked();
    test_decimal_overflow_and_exponent_notation_are_rejected();
    test_equivalent_frequency_and_time_units_normalize();
    test_output_and_working_set_budgets_are_enforced();
    test_percent_unit_is_tokenized_without_becoming_a_syntax_token();
    test_source_and_token_limits_are_bounded();
    std::cout << "Ventu .vnt frontend tests: passed\n";
    return 0;
}
