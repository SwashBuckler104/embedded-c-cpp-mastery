#include <stdint.h>
#include <string.h>

#include "api.h"
#include "emb_test.h"

enum { W = sizeof(uintptr_t) };

TEST(every_shift_and_size_matches_libc) {
    for (int shift = -20; shift <= 20; shift++) {
        for (size_t n = 0; n <= 100; n += 3) {
            for (size_t base = 40; base < 40 + W; base++) {
                _Alignas(16) unsigned char mine[256];
                _Alignas(16) unsigned char ref[256];
                for (size_t i = 0; i < sizeof mine; i++) {
                    mine[i] = ref[i] = (unsigned char)(i * 7u + 3u);
                }
                const size_t dst = (size_t)((int)base + shift);
                fast_memmove(mine + dst, mine + base, n);
                memmove(ref + dst, ref + base, n);
                if (memcmp(mine, ref, sizeof mine) != 0) {
                    CHECK_MEM(mine, ref, sizeof mine);
                    return;
                }
            }
        }
    }
}

TEST(word_body_in_both_directions) {
    _Alignas(16) unsigned char b[1200];
    for (size_t i = 0; i < sizeof b; i++) {
        b[i] = (unsigned char)i;
    }
    fast_memmove(b + 2 * W, b, 1000); /* backward, mutually aligned */
    CHECK(fast_memmove_words_last() >= (1000u - 2u * W) / W);
    for (size_t i = 0; i < 1000; i++) {
        if (b[2 * W + i] != (unsigned char)i) {
            CHECK_EQ(b[2 * W + i], (unsigned char)i);
            return;
        }
    }
    fast_memmove(b, b + W, 1000); /* forward */
    CHECK(fast_memmove_words_last() >= (1000u - 2u * W) / W);
}
