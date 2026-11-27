// WORKSHEET — generated from ../src by tools/gen_worksheets.py.
// Replace every `// TODO:` with your own code, then run:
//   cmake -B build -DBUILD_WORKSHEETS=ON && cmake --build build -- -k && ctest --test-dir build -R worksheet
// Compare with the reference solution in src/ only after you've tried.

// 02_oop / _2_overloading_and_defaults
// Java equivalent: _2MethodOverloading.java
//
// Overloading works like Java. C++ adds default arguments and some
// embedded-relevant traps: implicit conversions can pick an overload you
// didn't expect, and `explicit` constructors prevent accidental conversions.

#include <cstdint>
#include <cstdio>

#include "emb/check.hpp"

// Three overloads of a "log" function for a serial console.
const char* log_value(int32_t)   { return "int32"; }
const char* log_value(uint32_t)  { return "uint32"; }
const char* log_value(float)     { return "float"; }

// Default arguments: common for driver init functions.
struct UartInit {
    uint32_t baud;
    uint8_t data_bits;
    bool parity;
};

UartInit uart_init(uint32_t baud = 115200, uint8_t data_bits = 8, bool parity = false) {
    return UartInit{baud, data_bits, parity};
}

// A strong type: prevents passing "milliseconds" where "microseconds" is expected.
class Milliseconds {
public:
    explicit constexpr Milliseconds(uint32_t v) : value_(v) {}  // explicit = no silent conversion
    constexpr uint32_t count() const { return value_; }

private:
    uint32_t value_;
};

uint32_t to_ticks(Milliseconds ms, uint32_t tick_hz = 1000) {
    // TODO: ticks = ms * tick_hz / 1000
}

int main() {
    EMB_CHECK(log_value(int32_t{-1}) == log_value(int32_t{5}));
    EMB_CHECK(log_value(5U)[0] == 'u');        // literal 5U -> uint32 overload
    EMB_CHECK(log_value(1.5F)[0] == 'f');
    std::printf("log_value(-1)=%s  log_value(5U)=%s  log_value(1.5F)=%s\n",
                log_value(int32_t{-1}), log_value(5U), log_value(1.5F));

    const auto a = uart_init();
    const auto b = uart_init(9600);
    const auto c = uart_init(9600, 7, true);
    EMB_CHECK(a.baud == 115200 && a.data_bits == 8 && !a.parity);
    EMB_CHECK(b.baud == 9600 && b.data_bits == 8);
    EMB_CHECK(c.data_bits == 7 && c.parity);

    EMB_CHECK(to_ticks(Milliseconds{250}) == 250);
    EMB_CHECK(to_ticks(Milliseconds{250}, 32768) == 8192);
    // to_ticks(250);   // <- does NOT compile thanks to `explicit`. Try it!

    return emb::report("02_oop/_2_overloading_and_defaults");
}
