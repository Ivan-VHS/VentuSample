#ifndef VENTU_FUNDAMENTAL_ATOMS_HPP
#define VENTU_FUNDAMENTAL_ATOMS_HPP

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string_view>
#include <utility>

namespace ventu::atoms {

inline constexpr std::size_t atom_count = 136;

enum class Domain {
    HardwareFabric,
    BinarySemantics,
    CompilerRuntime,
};

enum class ExecutionClass {
    HardwareModel,
    PortableBinaryPrimitive,
    BinaryRepresentation,
    CompilerMetadata,
    HostRuntimeHandle,
};

struct AtomDescriptor {
    std::string_view id;
    std::uint16_t ordinal;
    Domain domain;
    ExecutionClass execution_class;
};

std::span<const AtomDescriptor> registry() noexcept;
std::optional<AtomDescriptor> find_atom(std::string_view id) noexcept;

bool extract_bits(std::uint64_t value, unsigned offset, unsigned width,
                  std::uint64_t& result) noexcept;
bool rotate_left(std::uint64_t value, unsigned amount, unsigned width,
                 std::uint64_t& result) noexcept;
unsigned population_count(std::uint64_t value) noexcept;
unsigned leading_zero_count(std::uint64_t value) noexcept;
unsigned trailing_zero_count(std::uint64_t value) noexcept;
bool byte_swap(std::uint64_t value, unsigned byte_count,
               std::uint64_t& result) noexcept;
bool validate_utf8(std::span<const std::byte> bytes) noexcept;
bool decode_vlq(std::span<const std::byte> bytes, std::uint64_t& value,
                std::size_t& consumed) noexcept;

} // namespace ventu::atoms

#endif
