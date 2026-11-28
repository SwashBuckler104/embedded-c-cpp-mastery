#include <stdint.h>
#include <string.h>

#include "api.h"
#include "emb_test.h"

TEST(fills_exact_range) {
    for (size_t n = 0; n <= 70; n++) {
        unsigned char b[80];
        memset(b, 0x11, sizeof b);
        CHECK_EQ_PTR(my_memset(b + 1, 0xA5, n), b + 1);
        for (size_t i = 0; i < n; i++) {
            if (b[1 + i] != 0xA5) {
                CHECK_EQ(b[1 + i], 0xA5);
                return;
            }
        }
        CHECK_EQ(b[0], 0x11);
        CHECK_EQ(b[1 + n], 0x11);
    }
}

TEST(only_low_byte_of_c) {
    unsigned char b[4];
    my_memset(b, 0x1FF, sizeof b);
    CHECK_EQ(b[3], 0xFF);
    my_memset(b, -1, sizeof b);
    CHECK_EQ(b[0], 0xFF);
}

TEST(int_array_gets_byte_pattern) {
    uint32_t w[2];
    my_memset(w, 1, sizeof w);
    CHECK_EQ(w[0], 0x01010101u);
}
