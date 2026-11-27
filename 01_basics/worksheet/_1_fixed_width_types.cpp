// WORKSHEET — generated from ../src by tools/gen_worksheets.py.
// Replace every `// TODO:` with your own code, then run:
//   cmake -B build -DBUILD_WORKSHEETS=ON && cmake --build build -- -k && ctest --test-dir build -R worksheet
// Compare with the reference solution in src/ only after you've tried.

// 01_basics / _1_fixed_width_types
// Java equivalent: IntegerTest.java / LongTest.java
//
// In Java `int` is ALWAYS 32 bits. In C++ `int` is "at least 16 bits" — on an
// 8-bit AVR it is 16, on a Cortex-M it is 32. Firmware therefore uses the
// fixed-width types from <cstdint> whenever the size matters (registers,
// protocols, file formats).

#include <cstdint>
#include <cstdio>
#include <limits>

#include "emb/check.hpp"

// Wrap-around of unsigned types is well-defined (modulo 2^N).
// Signed overflow is UNDEFINED BEHAVIOUR — the compiler may assume it never happens.
uint8_t increment_counter(uint8_t counter) {
    // TODO: return counter + 1, wrapping 255 -> 0 (beware integer promotion!)
}

// Integer promotion trap: uint8_t operands are promoted to int before maths.
bool promotion_trap() {
    uint8_t a = 200;
    uint8_t b = 100;
    // a + b is an *int* with value 300, NOT a uint8_t with value 44.
    auto sum = a + b;
    return sum == 300;
}

// Combine two bytes received over a bus into one 16-bit value (big-endian).
uint16_t make_u16(uint8_t high, uint8_t low) {
    // TODO: shift high byte left by 8 and OR in low byte
}

int main() {
    std::printf("sizeof(int)=%zu  sizeof(long)=%zu  sizeof(void*)=%zu  (host-dependent!)\n",
                sizeof(int), sizeof(long), sizeof(void*));

    EMB_CHECK(sizeof(uint8_t) == 1);
    EMB_CHECK(sizeof(int16_t) == 2);
    EMB_CHECK(sizeof(uint32_t) == 4);
    EMB_CHECK(sizeof(int64_t) == 8);

    // Java Integer.MAX_VALUE  <->  std::numeric_limits<int32_t>::max()
    EMB_CHECK(std::numeric_limits<int32_t>::max() == 2147483647);
    EMB_CHECK(std::numeric_limits<uint16_t>::max() == 65535U);

    EMB_CHECK(increment_counter(41) == 42);
    EMB_CHECK(increment_counter(255) == 0);   // wraps, well-defined for unsigned
    EMB_CHECK(promotion_trap());
    EMB_CHECK(make_u16(0x12, 0x34) == 0x1234);

    // "fast" and "least" types: let the compiler pick the best width.
    std::printf("sizeof(uint_fast8_t)=%zu sizeof(uint_least16_t)=%zu\n",
                sizeof(uint_fast8_t), sizeof(uint_least16_t));

    return emb::report("01_basics/_1_fixed_width_types");
}
