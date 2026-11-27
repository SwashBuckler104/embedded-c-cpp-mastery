// 10_memory_and_toolchain / _3_alignment_and_packing
// Java hides object layout entirely. In firmware, layout matters because:
//   - structs are sent over UART/CAN/BLE byte-for-byte
//   - DMA buffers often need 4/32-byte alignment
//   - some CPUs (Cortex-M0) FAULT on unaligned 32-bit access
//   - padding wastes precious RAM
//
// Rules: each member is aligned to its own size; the struct is padded to a
// multiple of its largest member. Order members largest -> smallest to minimise padding.

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "emb/check.hpp"

struct BadOrder {        // 1 + (3 pad) + 4 + 1 + (1 pad) + 2 = 12 bytes
    uint8_t a;
    uint32_t b;
    uint8_t c;
    uint16_t d;
};

struct GoodOrder {       // 4 + 2 + 1 + 1 = 8 bytes, same data
    uint32_t b;
    uint16_t d;
    uint8_t a;
    uint8_t c;
};

static_assert(sizeof(BadOrder) == 12);
static_assert(sizeof(GoodOrder) == 8);
static_assert(offsetof(BadOrder, b) == 4, "3 bytes of padding after `a`");

// A DMA buffer that must start on a 32-byte boundary (cache line on Cortex-M7).
alignas(32) std::array<uint8_t, 64> g_dma_buffer{};

// Wire protocol: never memcpy a struct straight onto the wire unless it's
// packed AND you've fixed the endianness. Safer: serialise field by field.
struct Telemetry {
    uint16_t id;
    int32_t temp_milli;
    uint8_t flags;
};

// Little-endian serialiser — portable regardless of host byte order/padding.
std::size_t serialize(const Telemetry& t, std::array<uint8_t, 7>& out) {
    // >>> SOLUTION: write id (2 bytes LE), temp_milli (4 bytes LE), flags (1 byte)
    const auto temp = static_cast<uint32_t>(t.temp_milli);
    out[0] = static_cast<uint8_t>(t.id & 0xFFU);
    out[1] = static_cast<uint8_t>(t.id >> 8U);
    out[2] = static_cast<uint8_t>(temp & 0xFFU);
    out[3] = static_cast<uint8_t>((temp >> 8U) & 0xFFU);
    out[4] = static_cast<uint8_t>((temp >> 16U) & 0xFFU);
    out[5] = static_cast<uint8_t>(temp >> 24U);
    out[6] = t.flags;
    return 7;
    // <<< SOLUTION
}

Telemetry deserialize(const std::array<uint8_t, 7>& in) {
    Telemetry t{};
    t.id = static_cast<uint16_t>(in[0] | (in[1] << 8U));
    const uint32_t temp = static_cast<uint32_t>(in[2]) | (static_cast<uint32_t>(in[3]) << 8U) |
                          (static_cast<uint32_t>(in[4]) << 16U) | (static_cast<uint32_t>(in[5]) << 24U);
    t.temp_milli = static_cast<int32_t>(temp);
    t.flags = in[6];
    return t;
}

// Reading a uint32 from an unaligned byte stream: use memcpy, never a pointer cast.
uint32_t read_u32_unaligned(const uint8_t* p) {
    uint32_t v;
    std::memcpy(&v, p, sizeof(v));   // compiles to a single load where the CPU allows it
    return v;
}

int main() {
    std::printf("sizeof(BadOrder)=%zu sizeof(GoodOrder)=%zu sizeof(Telemetry)=%zu\n",
                sizeof(BadOrder), sizeof(GoodOrder), sizeof(Telemetry));

    EMB_CHECK(reinterpret_cast<uintptr_t>(g_dma_buffer.data()) % 32 == 0);

    std::array<uint8_t, 7> wire{};
    const Telemetry sent{0x0102, -12'345, 0x81};
    EMB_CHECK(serialize(sent, wire) == 7);
    EMB_CHECK(wire[0] == 0x02 && wire[1] == 0x01);   // little-endian id
    const Telemetry got = deserialize(wire);
    EMB_CHECK(got.id == sent.id && got.temp_milli == sent.temp_milli && got.flags == sent.flags);

    const std::array<uint8_t, 8> stream{0xAA, 0x78, 0x56, 0x34, 0x12, 0, 0, 0};
    const uint32_t v = read_u32_unaligned(stream.data() + 1);   // odd address
    std::printf("unaligned read = 0x%08X\n", static_cast<unsigned>(v));
    EMB_CHECK(v == 0x12345678U || v == 0x78563412U);              // depends on host endianness

    return emb::report("10_memory_and_toolchain/_3_alignment_and_packing");
}
