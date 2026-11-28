#include <stdint.h>
#include <string.h>

#include "api.h"
#include "emb_test.h"

TEST(copies_and_returns_dst) {
    const char src[] = "flight controller";
    char dst[sizeof src] = {0};
    CHECK_EQ_PTR(my_memcpy(dst, src, sizeof src), dst);
    CHECK_STR(dst, src);
}

TEST(zero_length_touches_nothing) {
    unsigned char dst[4] = {1, 2, 3, 4};
    const unsigned char src[4] = {9, 9, 9, 9};
    my_memcpy(dst, src, 0);
    CHECK_EQ(dst[0], 1);
}

TEST(exact_range_with_guards) {
    for (size_t n = 0; n <= 70; n++) {
        unsigned char src[80];
        unsigned char dst[80];
        for (size_t i = 0; i < 80; i++) {
            src[i] = (unsigned char)(i * 7u + 1u);
            dst[i] = 0xEE;
        }
        my_memcpy(dst + 3, src + 5, n);
        CHECK_MEM(dst + 3, src + 5, n);
        CHECK_EQ(dst[2], 0xEE);
        CHECK_EQ(dst[3 + n], 0xEE);
    }
}
