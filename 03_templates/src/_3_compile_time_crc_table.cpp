// 03_templates / _3_compile_time_crc_table
// Real-world use of constexpr + templates: generate a CRC-8 lookup table at
// compile time. In C you'd paste 256 magic numbers; here the compiler computes
// them, they land in flash, and a static_assert proves the algorithm is right.

#include <array>
#include <cstdint>
#include <cstdio>
#include <span>

#include "emb/check.hpp"

// CRC-8/SMBUS: poly 0x07, init 0x00 (used by SMBus PEC, many sensors).
template <uint8_t Poly>
constexpr std::array<uint8_t, 256> make_crc8_table() {
    std::array<uint8_t, 256> table{};
    for (std::size_t i = 0; i < 256; ++i) {
        auto crc = static_cast<uint8_t>(i);
        // >>> SOLUTION: 8 rounds: if MSB set, shift left and XOR Poly, else just shift
        for (int bitn = 0; bitn < 8; ++bitn) {
            crc = (crc & 0x80U) != 0U ? static_cast<uint8_t>((crc << 1U) ^ Poly)
                                      : static_cast<uint8_t>(crc << 1U);
        }
        // <<< SOLUTION
        table[i] = crc;
    }
    return table;
}

constexpr auto kCrc8Table = make_crc8_table<0x07>();

constexpr uint8_t crc8(std::span<const uint8_t> data) {
    uint8_t crc = 0;
    for (uint8_t byte : data) {
        // >>> SOLUTION: one table lookup per byte
        crc = kCrc8Table[static_cast<uint8_t>(crc ^ byte)];
        // <<< SOLUTION
    }
    return crc;
}

// Standard check value: CRC-8/SMBUS of ASCII "123456789" is 0xF4.
constexpr std::array<uint8_t, 9> kCheckInput{'1', '2', '3', '4', '5', '6', '7', '8', '9'};
static_assert(crc8(kCheckInput) == 0xF4, "CRC-8 implementation is wrong");

int main() {
    const std::array<uint8_t, 3> frame{0x01, 0x23, 0x45};
    const uint8_t c = crc8(frame);
    std::printf("crc8({01 23 45}) = 0x%02X\n", c);

    // Appending the CRC and re-running gives 0 — that's how a receiver validates.
    const std::array<uint8_t, 4> with_crc{0x01, 0x23, 0x45, c};
    EMB_CHECK(crc8(with_crc) == 0);

    EMB_CHECK(kCrc8Table[1] == 0x07);
    EMB_CHECK(crc8(kCheckInput) == 0xF4);

    return emb::report("03_templates/_3_compile_time_crc_table");
}
