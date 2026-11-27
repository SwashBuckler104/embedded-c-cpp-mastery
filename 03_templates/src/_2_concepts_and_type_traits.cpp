// 03_templates / _2_concepts_and_type_traits
// Java bounds: <T extends Number>, <T extends Comparable<T>>
// C++20 concepts do the same job, with readable error messages, and
// <type_traits> lets you inspect types at compile time.

#include <concepts>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <type_traits>

#include "emb/check.hpp"

// Java: <T extends Number>  ->  C++: std::integral / std::floating_point
template <std::integral T>
constexpr T saturating_add(T a, T b) {
    // >>> SOLUTION: add, but clamp at numeric_limits max/min instead of overflowing
    if constexpr (std::is_unsigned_v<T>) {
        const T result = static_cast<T>(a + b);
        return result < a ? static_cast<T>(~T{0}) : result;
    } else {
        using Wide = long long;
        const Wide r = static_cast<Wide>(a) + static_cast<Wide>(b);
        constexpr Wide hi = static_cast<Wide>(std::numeric_limits<T>::max());
        constexpr Wide lo = static_cast<Wide>(std::numeric_limits<T>::min());
        return static_cast<T>(r > hi ? hi : (r < lo ? lo : r));
    }
    // <<< SOLUTION
}

// A custom concept: "something that looks like a register-access driver".
template <typename T>
concept RegisterBus = requires(T bus, uint8_t addr, uint8_t value) {
    { bus.read(addr) } -> std::same_as<uint8_t>;
    { bus.write(addr, value) } -> std::same_as<void>;
};

struct FakeI2c {
    uint8_t regs[256]{};
    uint8_t read(uint8_t addr) { return regs[addr]; }
    void write(uint8_t addr, uint8_t value) { regs[addr] = value; }
};

struct NotABus {
    int read() { return 0; }
};

static_assert(RegisterBus<FakeI2c>);
static_assert(!RegisterBus<NotABus>);

// Works with ANY bus type that satisfies the concept (I2C, SPI, mock...).
template <RegisterBus Bus>
void set_register_bits(Bus& bus, uint8_t addr, uint8_t mask) {
    // >>> SOLUTION: read-modify-write: read, OR mask, write back
    bus.write(addr, static_cast<uint8_t>(bus.read(addr) | mask));
    // <<< SOLUTION
}

// Type traits catch layout mistakes at compile time — critical for structs
// that are sent over a wire or overlaid on hardware.
struct __attribute__((packed)) SensorFrame {
    uint8_t id;
    uint16_t value;
    uint8_t crc;
};
static_assert(sizeof(SensorFrame) == 4, "frame must be exactly 4 bytes on the wire");
static_assert(std::is_trivially_copyable_v<SensorFrame>, "safe to memcpy");
static_assert(std::is_standard_layout_v<SensorFrame>);

int main() {
    EMB_CHECK(saturating_add<uint8_t>(250, 10) == 255);
    EMB_CHECK(saturating_add<uint8_t>(5, 10) == 15);
    EMB_CHECK(saturating_add<int16_t>(32000, 1000) == 32767);
    EMB_CHECK(saturating_add<int16_t>(-32000, -1000) == -32768);
    // saturating_add(1.0, 2.0);  // <- compile error: double is not std::integral

    FakeI2c i2c;
    i2c.write(0x20, 0b0000'0001);
    set_register_bits(i2c, 0x20, 0b1000'0000);
    EMB_CHECK(i2c.read(0x20) == 0b1000'0001);

    std::printf("sizeof(SensorFrame)=%zu (packed)\n", sizeof(SensorFrame));

    return emb::report("03_templates/_2_concepts_and_type_traits");
}
