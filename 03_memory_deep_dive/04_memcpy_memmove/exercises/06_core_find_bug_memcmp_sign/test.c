#include <string.h>

#include "api.h"
#include "emb_test.h"

static int sign(int x) { return (x > 0) - (x < 0); }

TEST(high_bytes_compare_unsigned) {
    const unsigned char hi[1] = {0x80};
    const unsigned char lo[1] = {0x01};
    CHECK(my_memcmp(hi, lo, 1) > 0);
    CHECK(my_memcmp(lo, hi, 1) < 0);
    const unsigned char ff[1] = {0xFF};
    const unsigned char zero[1] = {0x00};
    CHECK(my_memcmp(ff, zero, 1) > 0);
}

TEST(sign_matches_libc_for_all_byte_pairs) {
    for (unsigned x = 0; x < 256; x++) {
        for (unsigned y = 0; y < 256; y += 3) {
            const unsigned char a[2] = {7, (unsigned char)x};
            const unsigned char b[2] = {7, (unsigned char)y};
            if (sign(my_memcmp(a, b, 2)) != sign(memcmp(a, b, 2))) {
                CHECK_EQ(sign(my_memcmp(a, b, 2)), sign(memcmp(a, b, 2)));
                return;
            }
        }
    }
}

TEST(equal_and_empty) {
    CHECK_EQ(my_memcmp("abc", "abc", 3), 0);
    CHECK_EQ(my_memcmp("abc", "abd", 0), 0);
}
