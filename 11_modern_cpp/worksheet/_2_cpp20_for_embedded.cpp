// WORKSHEET — generated from ../src by tools/gen_worksheets.py.
// Replace every `// TODO:` with your own code, then run:
//   cmake -B build -DBUILD_WORKSHEETS=ON && cmake --build build -- -k && ctest --test-dir build -R worksheet
// Compare with the reference solution in src/ only after you've tried.

// 11_modern_cpp / _2_cpp20_for_embedded
// C++20 features worth using on microcontrollers (GCC 10+ / arm-none-eabi 10+):
//   std::span          - pointer + length in one object (replaces `uint8_t* buf, size_t len`)
//   concepts           - see 03_templates/_2
//   consteval          - force compile-time evaluation
//   constinit          - guarantee a global is initialised at compile time (no static-init-order bugs)
//   designated inits   - readable config structs: {.baud = 115200, .parity = ...}
//   <bit>              - see 01_basics/_2
//   std::to_underlying is C++23; we write our own here.
//   [[likely]] / [[unlikely]] - branch hints for hot ISR paths

#include <array>
#include <cstdint>
#include <cstdio>
#include <span>
#include <type_traits>

#include "emb/check.hpp"

// ---- std::span: one parameter instead of (pointer, length) ---------------
uint8_t checksum(std::span<const uint8_t> data) {
    // TODO: 8-bit two's-complement checksum: negate the sum of all bytes
}

// Fixed-extent span: the size is part of the type and checked at compile time.
void set_mac(std::span<uint8_t, 6> dst, std::span<const uint8_t, 6> src) {
    for (std::size_t i = 0; i < 6; ++i) {
        dst[i] = src[i];
    }
}

// ---- Designated initialisers: self-documenting driver config -------------
enum class Parity : uint8_t { None, Even, Odd };
struct UartConfig {
    uint32_t baud = 115200;
    uint8_t data_bits = 8;
    Parity parity = Parity::None;
    uint8_t stop_bits = 1;
};

// ---- consteval + constinit -----------------------------------------------
consteval uint32_t ms_to_ticks(uint32_t ms, uint32_t tick_hz) { return ms * tick_hz / 1000U; }

constinit uint32_t g_heartbeat_ticks = ms_to_ticks(500, 1000);   // guaranteed no runtime init

template <typename E>
constexpr auto to_underlying(E e) noexcept {
    return static_cast<std::underlying_type_t<E>>(e);
}

// ---- [[likely]] / [[unlikely]] on a hot path ------------------------------
uint32_t g_errors = 0;
uint32_t process_byte(uint8_t b) {
    if (b == 0xFF) [[unlikely]] {   // framing error, rare
        ++g_errors;
        return 0;
    }
    return b;
}

int main() {
    const std::array<uint8_t, 4> frame{0x10, 0x20, 0x30, 0x40};
    const uint8_t cs = checksum(frame);              // array -> span implicitly
    EMB_CHECK(cs == 0x60);
    std::array<uint8_t, 5> with_cs{0x10, 0x20, 0x30, 0x40, cs};
    EMB_CHECK(checksum(with_cs) == 0);               // valid frame sums to 0

    // Sub-spans without copying
    std::span<const uint8_t> whole(with_cs);
    EMB_CHECK(whole.first(2).size() == 2);
    EMB_CHECK(whole.last(1)[0] == cs);
    EMB_CHECK(whole.subspan(1, 2)[1] == 0x30);

    std::array<uint8_t, 6> mac{};
    constexpr std::array<uint8_t, 6> kMac{0x02, 0x00, 0x5E, 0x10, 0x20, 0x30};
    set_mac(mac, kMac);
    EMB_CHECK(mac[2] == 0x5E);
    // std::array<uint8_t, 4> short_mac{}; set_mac(short_mac, kMac);   // <- compile error

    constexpr UartConfig gps_uart{.baud = 9600, .parity = Parity::Even};
    static_assert(gps_uart.data_bits == 8);              // untouched fields keep defaults
    EMB_CHECK(to_underlying(gps_uart.parity) == 1);

    EMB_CHECK(g_heartbeat_ticks == 500);

    uint32_t total = 0;
    for (uint8_t b : std::array<uint8_t, 3>{0x01, 0xFF, 0x02}) {
        total += process_byte(b);
    }
    EMB_CHECK(total == 3 && g_errors == 1);

    std::printf("sizeof(span<const uint8_t>)=%zu, sizeof(span<uint8_t,6>)=%zu\n",
                sizeof(std::span<const uint8_t>), sizeof(std::span<uint8_t, 6>));
    return emb::report("11_modern_cpp/_2_cpp20_for_embedded");
}
