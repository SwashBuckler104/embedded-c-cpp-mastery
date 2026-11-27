// 01_basics / _2_bit_manipulation
// Java has bitwise operators too, but in firmware they are daily bread:
// every peripheral is configured by setting/clearing bits in registers.

#include <bit>
#include <cstdint>
#include <cstdio>

#include "emb/check.hpp"

constexpr uint32_t bit(uint32_t n) { return 1U << n; }

constexpr uint32_t set_bit(uint32_t reg, uint32_t n) {
    // >>> SOLUTION: OR with the mask
    return reg | bit(n);
    // <<< SOLUTION
}

constexpr uint32_t clear_bit(uint32_t reg, uint32_t n) {
    // >>> SOLUTION: AND with the inverted mask
    return reg & ~bit(n);
    // <<< SOLUTION
}

constexpr uint32_t toggle_bit(uint32_t reg, uint32_t n) {
    // >>> SOLUTION: XOR with the mask
    return reg ^ bit(n);
    // <<< SOLUTION
}

constexpr bool test_bit(uint32_t reg, uint32_t n) {
    // >>> SOLUTION: AND with mask, compare against 0
    return (reg & bit(n)) != 0U;
    // <<< SOLUTION
}

// Write `value` into a field of `width` bits starting at `offset`,
// leaving all other bits untouched (read-modify-write).
constexpr uint32_t write_field(uint32_t reg, uint32_t offset, uint32_t width, uint32_t value) {
    // >>> SOLUTION: build mask, clear field, OR in shifted+masked value
    const uint32_t mask = ((1U << width) - 1U) << offset;
    return (reg & ~mask) | ((value << offset) & mask);
    // <<< SOLUTION
}

constexpr uint32_t read_field(uint32_t reg, uint32_t offset, uint32_t width) {
    // >>> SOLUTION: shift down then mask
    return (reg >> offset) & ((1U << width) - 1U);
    // <<< SOLUTION
}

constexpr bool is_power_of_two(uint32_t x) {
    // >>> SOLUTION: x != 0 and x has exactly one bit set
    return x != 0U && (x & (x - 1U)) == 0U;
    // <<< SOLUTION
}

// These run at COMPILE time — zero runtime cost, and a wrong answer fails the build.
static_assert(set_bit(0b0000, 2) == 0b0100);
static_assert(clear_bit(0b1111, 0) == 0b1110);
static_assert(write_field(0xFFFF'FFFF, 4, 4, 0x0) == 0xFFFF'FF0F);

int main() {
    uint32_t gpio_moder = 0;  // pretend register

    gpio_moder = set_bit(gpio_moder, 5);
    EMB_CHECK(test_bit(gpio_moder, 5));
    gpio_moder = toggle_bit(gpio_moder, 5);
    EMB_CHECK(!test_bit(gpio_moder, 5));

    // Configure pin 3 as "output" (mode 0b01) in a 2-bits-per-pin register.
    gpio_moder = write_field(gpio_moder, 3 * 2, 2, 0b01);
    EMB_CHECK(read_field(gpio_moder, 3 * 2, 2) == 0b01);

    EMB_CHECK(is_power_of_two(64));
    EMB_CHECK(!is_power_of_two(65));

    // C++20 <bit> gives you the CPU's fast instructions portably.
    EMB_CHECK(std::popcount(0b1011'0001U) == 4);
    EMB_CHECK(std::countr_zero(0b1000U) == 3);   // index of lowest set bit
    EMB_CHECK(std::bit_width(255U) == 8);        // bits needed to store 255
    EMB_CHECK(std::rotl(uint8_t{0b1000'0001}, 1) == 0b0000'0011);

    // Reinterpret a float's bits safely (no UB, unlike pointer casts).
    const auto raw = std::bit_cast<uint32_t>(1.0F);
    std::printf("bits of 1.0f = 0x%08X\n", static_cast<unsigned>(raw));
    EMB_CHECK(raw == 0x3F80'0000U);

    return emb::report("01_basics/_2_bit_manipulation");
}
