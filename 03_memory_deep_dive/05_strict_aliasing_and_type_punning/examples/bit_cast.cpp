/*
 * bit_cast.cpp - std::bit_cast: a well-defined, constexpr view of an object's bits (C++20)
 *
 * std::bit_cast<To>(from) copies the bits of `from` into a new object of
 * type To. Both types must have the same size and be trivially copyable; the
 * compiler checks this. Unlike reading another union member (undefined in
 * C++), it is well defined, and it works at compile time.
 * C++17 and earlier: use std::memcpy (the compiler removes the copy).
 *
 * Build and run:
 *   g++ -std=c++20 -Wall -Wextra -g bit_cast.cpp -o bit_cast && ./bit_cast
 */
#include <bit>
#include <cstdint>
#include <cstdio>
#include <cstring>

using namespace std;

// Evaluated at compile time: the build fails if it is false.
static_assert(bit_cast<uint32_t>(1.0f) == 0x3F800000u);

int main() {
    printf("--- 1. bit_cast there and back ---\n");
    const double d = -2.5;
    const auto bits = bit_cast<uint64_t>(d);
    printf("bits of -2.5      = 0x%016llX\n", static_cast<unsigned long long>(bits));
    printf("sign bit (bit 63) = %u\n", static_cast<unsigned>(bits >> 63));
    printf("back to double    = %g  (the same value: no information lost)\n",
           bit_cast<double>(bits));

    printf("\n--- 2. The C++17 way: std::memcpy ---\n");
    const float f = 3.0f;
    uint32_t u = 0;
    memcpy(&u, &f, sizeof u);
    printf("bits of 3.0f = 0x%08X\n", static_cast<unsigned>(u));
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. bit_cast there and back ---
 *   bits of -2.5      = 0xC004000000000000
 *   sign bit (bit 63) = 1
 *   back to double    = -2.5  (the same value: no information lost)
 *
 *   --- 2. The C++17 way: std::memcpy ---
 *   bits of 3.0f = 0x40400000
 */
