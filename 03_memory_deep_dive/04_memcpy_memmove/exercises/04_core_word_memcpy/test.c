#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "api.h"
#include "emb_test.h"

enum { W = sizeof(uintptr_t) };

TEST(random_sizes_and_offsets_match_libc) {
    uint32_t seed = 7u;
    for (int iter = 0; iter < 4000; iter++) {
        seed = seed * 1664525u + 1013904223u;
        const size_t n = (seed >> 8) % 300u;
        const size_t so = (seed >> 20) % 16u;
        const size_t doff = (seed >> 24) % 16u;
        /* exact-size heap buffers: ASan flags any access past the ends */
        unsigned char *src = malloc(so + n + 1);
        unsigned char *dst = malloc(doff + n + 1);
        REQUIRE(src != NULL && dst != NULL);
        for (size_t i = 0; i < so + n + 1; i++) {
            src[i] = (unsigned char)(i * 31u + (size_t)iter);
        }
        memset(dst, 0xEE, doff + n + 1);
        CHECK_EQ_PTR(fast_memcpy(dst + doff, src + so, n), dst + doff);
        const int ok = memcmp(dst + doff, src + so, n) == 0 && dst[doff + n] == 0xEE &&
                       (doff == 0 || dst[doff - 1] == 0xEE);
        free(src);
        free(dst);
        if (!ok) {
            CHECK(ok);
            return;
        }
    }
}

TEST(uses_words_when_mutually_aligned) {
    _Alignas(16) unsigned char src[1024];
    _Alignas(16) unsigned char dst[1024];
    for (size_t i = 0; i < sizeof src; i++) {
        src[i] = (unsigned char)i;
    }
    fast_memcpy(dst + 3, src + 3, 1000); /* same misalignment */
    CHECK_MEM(dst + 3, src + 3, 1000);
    CHECK(fast_memcpy_words_last() >= (1000u - 2u * W) / W);
    fast_memcpy(dst, src, 1024);
    CHECK_EQ(fast_memcpy_words_last(), 1024u / W);
}

TEST(falls_back_when_misalignments_differ) {
    _Alignas(16) unsigned char src[256];
    _Alignas(16) unsigned char dst[256];
    for (size_t i = 0; i < sizeof src; i++) {
        src[i] = (unsigned char)(255u - i);
    }
    fast_memcpy(dst + 1, src + 2, 200);
    CHECK_MEM(dst + 1, src + 2, 200);
}
