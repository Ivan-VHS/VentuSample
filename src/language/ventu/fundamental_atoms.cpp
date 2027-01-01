#include "fundamental_atoms.hpp"

#include <array>
#include <bit>
#include <limits>

namespace ventu::atoms {
namespace {

constexpr std::array<AtomDescriptor, atom_count> kRegistry{{
    AtomDescriptor{"transistor", 1u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"logic_gate", 2u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"clock_tick", 3u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"signal_edge", 4u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"propagation_delay", 5u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"setup_hold_time", 6u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"metastability", 7u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"voltage_level", 8u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"leakage_current", 9u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"gate_capacitance", 10u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"pcb_trace", 11u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"via", 12u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"pin", 13u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"bus", 14u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"bus_arbitration", 15u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"die", 16u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"interposer", 17u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"through_silicon_via", 18u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"flip_flop", 19u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"latch", 20u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"sram_cell", 21u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"dram_capacitor", 22u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"row_column_address", 23u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"refresh_cycle", 24u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"bank_group", 25u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"memory_channel", 26u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"memory_rank", 27u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"ecc_bit", 28u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"parity_bit", 29u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"cache_line", 30u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"cache_tag_set_way", 31u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"mesi_state", 32u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"store_buffer_entry", 33u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"load_queue_entry", 34u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"reorder_buffer_entry", 35u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"reservation_station", 36u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"branch_predictor_entry", 37u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"tlb_entry", 38u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"page_table_entry", 39u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"model_specific_register", 40u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"control_status_register", 41u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"general_purpose_register", 42u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"vector_register", 43u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"flag_condition_code", 44u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"micro_operation", 45u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"efuse", 46u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"jtag_test_access_port", 47u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"scan_chain", 48u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"power_gate", 49u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"clock_gate", 50u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"pll_phase", 51u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"serdes_lane", 52u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"link_symbol", 53u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"scrambler_seed", 54u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"training_pattern", 55u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"eye_diagram_point", 56u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"impedance_match", 57u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"crosstalk_victim", 58u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"ground_bounce", 59u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"thermal_throttle_step", 60u, Domain::HardwareFabric, ExecutionClass::HardwareModel},
    AtomDescriptor{"sign_bit", 61u, Domain::BinarySemantics, ExecutionClass::PortableBinaryPrimitive},
    AtomDescriptor{"exponent_field", 62u, Domain::BinarySemantics, ExecutionClass::PortableBinaryPrimitive},
    AtomDescriptor{"mantissa_significand", 63u, Domain::BinarySemantics, ExecutionClass::PortableBinaryPrimitive},
    AtomDescriptor{"nan_payload", 64u, Domain::BinarySemantics, ExecutionClass::PortableBinaryPrimitive},
    AtomDescriptor{"denormal_subnormal", 65u, Domain::BinarySemantics, ExecutionClass::PortableBinaryPrimitive},
    AtomDescriptor{"infinity_representation", 66u, Domain::BinarySemantics, ExecutionClass::PortableBinaryPrimitive},
    AtomDescriptor{"twos_complement", 67u, Domain::BinarySemantics, ExecutionClass::PortableBinaryPrimitive},
    AtomDescriptor{"saturation_flag", 68u, Domain::BinarySemantics, ExecutionClass::PortableBinaryPrimitive},
    AtomDescriptor{"carry_borrow_propagate", 69u, Domain::BinarySemantics, ExecutionClass::PortableBinaryPrimitive},
    AtomDescriptor{"alignment_padding", 70u, Domain::BinarySemantics, ExecutionClass::PortableBinaryPrimitive},
    AtomDescriptor{"endianness_marker", 71u, Domain::BinarySemantics, ExecutionClass::PortableBinaryPrimitive},
    AtomDescriptor{"bitfield_mask", 72u, Domain::BinarySemantics, ExecutionClass::PortableBinaryPrimitive},
    AtomDescriptor{"shift_amount", 73u, Domain::BinarySemantics, ExecutionClass::PortableBinaryPrimitive},
    AtomDescriptor{"rotate_wrap", 74u, Domain::BinarySemantics, ExecutionClass::PortableBinaryPrimitive},
    AtomDescriptor{"population_count", 75u, Domain::BinarySemantics, ExecutionClass::PortableBinaryPrimitive},
    AtomDescriptor{"leading_zero_count", 76u, Domain::BinarySemantics, ExecutionClass::PortableBinaryPrimitive},
    AtomDescriptor{"trailing_zero_count", 77u, Domain::BinarySemantics, ExecutionClass::PortableBinaryPrimitive},
    AtomDescriptor{"bit_scan_forward_reverse", 78u, Domain::BinarySemantics, ExecutionClass::PortableBinaryPrimitive},
    AtomDescriptor{"byte_swap", 79u, Domain::BinarySemantics, ExecutionClass::PortableBinaryPrimitive},
    AtomDescriptor{"nibble", 80u, Domain::BinarySemantics, ExecutionClass::PortableBinaryPrimitive},
    AtomDescriptor{"machine_word_halfword_doubleword", 81u, Domain::BinarySemantics, ExecutionClass::BinaryRepresentation},
    AtomDescriptor{"sentinel_value", 82u, Domain::BinarySemantics, ExecutionClass::BinaryRepresentation},
    AtomDescriptor{"magic_number", 83u, Domain::BinarySemantics, ExecutionClass::BinaryRepresentation},
    AtomDescriptor{"checksum_crc_residue", 84u, Domain::BinarySemantics, ExecutionClass::BinaryRepresentation},
    AtomDescriptor{"hash_digest_word", 85u, Domain::BinarySemantics, ExecutionClass::BinaryRepresentation},
    AtomDescriptor{"nonce", 86u, Domain::BinarySemantics, ExecutionClass::BinaryRepresentation},
    AtomDescriptor{"salt", 87u, Domain::BinarySemantics, ExecutionClass::BinaryRepresentation},
    AtomDescriptor{"initialization_vector", 88u, Domain::BinarySemantics, ExecutionClass::BinaryRepresentation},
    AtomDescriptor{"key_schedule_round_key", 89u, Domain::BinarySemantics, ExecutionClass::BinaryRepresentation},
    AtomDescriptor{"s_box_entry", 90u, Domain::BinarySemantics, ExecutionClass::BinaryRepresentation},
    AtomDescriptor{"permutation_index", 91u, Domain::BinarySemantics, ExecutionClass::BinaryRepresentation},
    AtomDescriptor{"entropy_bit", 92u, Domain::BinarySemantics, ExecutionClass::BinaryRepresentation},
    AtomDescriptor{"timestamp_tick", 93u, Domain::BinarySemantics, ExecutionClass::BinaryRepresentation},
    AtomDescriptor{"epoch_offset", 94u, Domain::BinarySemantics, ExecutionClass::BinaryRepresentation},
    AtomDescriptor{"leap_second_indicator", 95u, Domain::BinarySemantics, ExecutionClass::BinaryRepresentation},
    AtomDescriptor{"timezone_bias", 96u, Domain::BinarySemantics, ExecutionClass::BinaryRepresentation},
    AtomDescriptor{"utf_8_continuation_byte", 97u, Domain::BinarySemantics, ExecutionClass::BinaryRepresentation},
    AtomDescriptor{"utf_16_surrogate_pair", 98u, Domain::BinarySemantics, ExecutionClass::BinaryRepresentation},
    AtomDescriptor{"null_terminator", 99u, Domain::BinarySemantics, ExecutionClass::BinaryRepresentation},
    AtomDescriptor{"length_prefix", 100u, Domain::BinarySemantics, ExecutionClass::BinaryRepresentation},
    AtomDescriptor{"token_kind", 101u, Domain::CompilerRuntime, ExecutionClass::CompilerMetadata},
    AtomDescriptor{"source_location", 102u, Domain::CompilerRuntime, ExecutionClass::CompilerMetadata},
    AtomDescriptor{"span_range", 103u, Domain::CompilerRuntime, ExecutionClass::CompilerMetadata},
    AtomDescriptor{"interned_string_id", 104u, Domain::CompilerRuntime, ExecutionClass::CompilerMetadata},
    AtomDescriptor{"symbol_index", 105u, Domain::CompilerRuntime, ExecutionClass::CompilerMetadata},
    AtomDescriptor{"scope_depth", 106u, Domain::CompilerRuntime, ExecutionClass::CompilerMetadata},
    AtomDescriptor{"de_bruijn_index", 107u, Domain::CompilerRuntime, ExecutionClass::CompilerMetadata},
    AtomDescriptor{"type_tag", 108u, Domain::CompilerRuntime, ExecutionClass::CompilerMetadata},
    AtomDescriptor{"vtable_slot", 109u, Domain::CompilerRuntime, ExecutionClass::CompilerMetadata},
    AtomDescriptor{"itable_offset", 110u, Domain::CompilerRuntime, ExecutionClass::CompilerMetadata},
    AtomDescriptor{"stack_frame_pointer", 111u, Domain::CompilerRuntime, ExecutionClass::CompilerMetadata},
    AtomDescriptor{"return_address", 112u, Domain::CompilerRuntime, ExecutionClass::CompilerMetadata},
    AtomDescriptor{"stack_slot", 113u, Domain::CompilerRuntime, ExecutionClass::CompilerMetadata},
    AtomDescriptor{"register_class", 114u, Domain::CompilerRuntime, ExecutionClass::CompilerMetadata},
    AtomDescriptor{"live_interval", 115u, Domain::CompilerRuntime, ExecutionClass::CompilerMetadata},
    AtomDescriptor{"use_def_chain_link", 116u, Domain::CompilerRuntime, ExecutionClass::CompilerMetadata},
    AtomDescriptor{"phi_node_operand", 117u, Domain::CompilerRuntime, ExecutionClass::CompilerMetadata},
    AtomDescriptor{"basic_block_id", 118u, Domain::CompilerRuntime, ExecutionClass::CompilerMetadata},
    AtomDescriptor{"dominance_frontier_node", 119u, Domain::CompilerRuntime, ExecutionClass::CompilerMetadata},
    AtomDescriptor{"loop_nest_depth", 120u, Domain::CompilerRuntime, ExecutionClass::CompilerMetadata},
    AtomDescriptor{"induction_variable_step", 121u, Domain::CompilerRuntime, ExecutionClass::CompilerMetadata},
    AtomDescriptor{"memory_alias_set", 122u, Domain::CompilerRuntime, ExecutionClass::CompilerMetadata},
    AtomDescriptor{"escape_analysis_bit", 123u, Domain::CompilerRuntime, ExecutionClass::CompilerMetadata},
    AtomDescriptor{"inline_threshold_score", 124u, Domain::CompilerRuntime, ExecutionClass::CompilerMetadata},
    AtomDescriptor{"debug_info_tag", 125u, Domain::CompilerRuntime, ExecutionClass::CompilerMetadata},
    AtomDescriptor{"relocation_type", 126u, Domain::CompilerRuntime, ExecutionClass::CompilerMetadata},
    AtomDescriptor{"section_attribute", 127u, Domain::CompilerRuntime, ExecutionClass::CompilerMetadata},
    AtomDescriptor{"segment_selector", 128u, Domain::CompilerRuntime, ExecutionClass::CompilerMetadata},
    AtomDescriptor{"descriptor_privilege_level", 129u, Domain::CompilerRuntime, ExecutionClass::CompilerMetadata},
    AtomDescriptor{"interrupt_vector_index", 130u, Domain::CompilerRuntime, ExecutionClass::CompilerMetadata},
    AtomDescriptor{"syscall_number", 131u, Domain::CompilerRuntime, ExecutionClass::HostRuntimeHandle},
    AtomDescriptor{"file_descriptor", 132u, Domain::CompilerRuntime, ExecutionClass::HostRuntimeHandle},
    AtomDescriptor{"inode_number", 133u, Domain::CompilerRuntime, ExecutionClass::HostRuntimeHandle},
    AtomDescriptor{"block_number", 134u, Domain::CompilerRuntime, ExecutionClass::HostRuntimeHandle},
    AtomDescriptor{"mutex_spin_count", 135u, Domain::CompilerRuntime, ExecutionClass::HostRuntimeHandle},
    AtomDescriptor{"futex_word", 136u, Domain::CompilerRuntime, ExecutionClass::HostRuntimeHandle}
}};

constexpr std::uint64_t width_mask(unsigned width) noexcept
{
    return width == 64u ? std::numeric_limits<std::uint64_t>::max()
                        : (width == 0u ? 0u : (UINT64_C(1) << width) - 1u);
}

} // namespace

std::span<const AtomDescriptor> registry() noexcept
{
    return kRegistry;
}

std::optional<AtomDescriptor> find_atom(std::string_view id) noexcept
{
    for (const auto& descriptor : kRegistry) {
        if (descriptor.id == id) return descriptor;
    }
    return std::nullopt;
}

bool extract_bits(std::uint64_t value, unsigned offset, unsigned width,
                  std::uint64_t& result) noexcept
{
    if (width == 0u || width > 64u || offset >= 64u || width > 64u - offset) {
        return false;
    }
    result = (value >> offset) & width_mask(width);
    return true;
}

bool rotate_left(std::uint64_t value, unsigned amount, unsigned width,
                 std::uint64_t& result) noexcept
{
    if (width == 0u || width > 64u) return false;
    const std::uint64_t mask = width_mask(width);
    const unsigned shift = amount % width;
    value &= mask;
    result = shift == 0u ? value :
             ((value << shift) | (value >> (width - shift))) & mask;
    return true;
}

unsigned population_count(std::uint64_t value) noexcept
{
    return static_cast<unsigned>(std::popcount(value));
}

unsigned leading_zero_count(std::uint64_t value) noexcept
{
    return static_cast<unsigned>(std::countl_zero(value));
}

unsigned trailing_zero_count(std::uint64_t value) noexcept
{
    return static_cast<unsigned>(std::countr_zero(value));
}

bool byte_swap(std::uint64_t value, unsigned byte_count,
               std::uint64_t& result) noexcept
{
    if (byte_count == 0u || byte_count > 8u) return false;
    std::uint64_t swapped = 0u;
    for (unsigned index = 0u; index < byte_count; ++index) {
        swapped = (swapped << 8u) | (value & UINT64_C(0xff));
        value >>= 8u;
    }
    result = swapped;
    return true;
}

bool validate_utf8(std::span<const std::byte> bytes) noexcept
{
    std::size_t index = 0u;
    while (index < bytes.size()) {
        const auto first = std::to_integer<std::uint8_t>(bytes[index]);
        std::size_t continuation = 0u;
        std::uint8_t second_min = 0x80u;
        std::uint8_t second_max = 0xbfu;
        if (first <= 0x7fu) {
            ++index;
            continue;
        } else if (first >= 0xc2u && first <= 0xdfu) {
            continuation = 1u;
        } else if (first >= 0xe0u && first <= 0xefu) {
            continuation = 2u;
            if (first == 0xe0u) second_min = 0xa0u;
            if (first == 0xedu) second_max = 0x9fu;
        } else if (first >= 0xf0u && first <= 0xf4u) {
            continuation = 3u;
            if (first == 0xf0u) second_min = 0x90u;
            if (first == 0xf4u) second_max = 0x8fu;
        } else {
            return false;
        }
        if (continuation > bytes.size() - index - 1u) return false;
        const auto second = std::to_integer<std::uint8_t>(bytes[index + 1u]);
        if (second < second_min || second > second_max) return false;
        for (std::size_t offset = 2u; offset <= continuation; ++offset) {
            const auto next = std::to_integer<std::uint8_t>(bytes[index + offset]);
            if (next < 0x80u || next > 0xbfu) return false;
        }
        index += continuation + 1u;
    }
    return true;
}

bool decode_vlq(std::span<const std::byte> bytes, std::uint64_t& value,
                std::size_t& consumed) noexcept
{
    std::uint64_t decoded = 0u;
    constexpr std::uint64_t max_value = std::numeric_limits<std::uint64_t>::max();
    for (std::size_t index = 0u; index < 10u; ++index) {
        if (index >= bytes.size()) return false;
        const auto byte = std::to_integer<std::uint8_t>(bytes[index]);
        const std::uint64_t payload = static_cast<std::uint64_t>(byte & 0x7fu);
        if (decoded > (max_value - payload) / UINT64_C(128)) return false;
        decoded = decoded * UINT64_C(128) + payload;
        if ((byte & 0x80u) == 0u) {
            value = decoded;
            consumed = index + 1u;
            return true;
        }
    }
    return false;
}

} // namespace ventu::atoms
