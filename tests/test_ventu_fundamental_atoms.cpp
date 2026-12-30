#include "fundamental_atoms.hpp"

#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>

int main()
{
    using namespace ventu::atoms;

    assert(registry().size() == atom_count);
    const auto transistor = find_atom("transistor");
    assert(transistor.has_value());
    assert(transistor->ordinal == 1u);
    assert(transistor->execution_class == ExecutionClass::HardwareModel);
    assert(find_atom("futex_word")->ordinal == 136u);
    assert(!find_atom("not_an_atom").has_value());

    std::uint64_t result = 0u;
    assert(extract_bits(UINT64_C(0x1234), 8u, 8u, result));
    assert(result == UINT64_C(0x12));
    assert(!extract_bits(0u, 63u, 2u, result));
    assert(rotate_left(UINT64_C(0x81), 1u, 8u, result));
    assert(result == UINT64_C(0x03));
    assert(!rotate_left(0u, 1u, 0u, result));
    assert(population_count(UINT64_C(0xf0f0)) == 8u);
    assert(leading_zero_count(0u) == 64u);
    assert(trailing_zero_count(0u) == 64u);
    assert(byte_swap(UINT64_C(0x12345678), 4u, result));
    assert(result == UINT64_C(0x78563412));
    assert(!byte_swap(0u, 9u, result));

    const std::array valid_utf8{
        std::byte{0xf0}, std::byte{0x9f}, std::byte{0x8e}, std::byte{0x80}
    };
    const std::array invalid_utf8{std::byte{0xc0}, std::byte{0x80}};
    assert(validate_utf8(valid_utf8));
    assert(!validate_utf8(invalid_utf8));

    const std::array vlq{std::byte{0x81}, std::byte{0x00}};
    std::size_t consumed = 0u;
    assert(decode_vlq(vlq, result, consumed));
    assert(result == 128u && consumed == 2u);
    assert(!decode_vlq(std::span<const std::byte>{vlq.data(), 1u}, result, consumed));
    return 0;
}
