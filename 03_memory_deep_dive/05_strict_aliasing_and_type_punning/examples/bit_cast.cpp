/*
 * bit_cast.cpp - C++20 std::bit_cast<To>(from): a constexpr-capable,
 * well-defined reinterpretation of an object's bits. Requires equal sizes
 * and trivially copyable types; checked at compile time.
 * C++17 and earlier: use std::memcpy (the compiler removes the copy).
 */
#include <bit>
#include <cstdint>
#include <cstring>

#include "emb_test.h"

static_assert(std::bit_cast<std::uint32_t>(1.0f) == 0x3F800000u, "evaluated at compile time");

TEST(bit_cast_round_trip) {
    const double d = -2.5;
    const auto bits = std::bit_cast<std::uint64_t>(d);
    CHECK_EQ(bits >> 63, 1u); /* sign bit */
    CHECK(std::bit_cast<double>(bits) == d);
}

TEST(memcpy_equivalent_for_cpp17) {
    const float f = 3.0f;
    std::uint32_t u = 0;
    std::memcpy(&u, &f, sizeof u);
    CHECK_EQ(u, std::bit_cast<std::uint32_t>(f));
}
