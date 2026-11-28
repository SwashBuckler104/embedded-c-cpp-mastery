#include <bit>
#include <cstdint>

#include "bit_cast.hpp"
#include "emb_test.h"

struct Pair {
    std::uint16_t a;
    std::uint16_t b;
};

TEST(float_and_double) {
    CHECK_EQ(my_bit_cast<std::uint32_t>(1.0f), 0x3F800000u);
    CHECK_EQ(my_bit_cast<std::uint64_t>(-2.0), 0xC000000000000000ull);
    CHECK(my_bit_cast<float>(0x40490FDBu) == 3.14159274f);
}

TEST(matches_std_bit_cast) {
    const double vals[] = {0.0, -0.0, 1e300, 5e-324, 123.456};
    for (double v : vals) {
        CHECK_EQ(my_bit_cast<std::uint64_t>(v), std::bit_cast<std::uint64_t>(v));
    }
}

TEST(struct_round_trip) {
    const Pair p{0x1234, 0xABCD};
    const auto u = my_bit_cast<std::uint32_t>(p);
    const auto back = my_bit_cast<Pair>(u);
    CHECK_EQ(back.a, 0x1234);
    CHECK_EQ(back.b, 0xABCD);
}
