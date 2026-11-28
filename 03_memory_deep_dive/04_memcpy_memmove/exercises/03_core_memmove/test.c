#include <string.h>

#include "api.h"
#include "emb_test.h"

TEST(every_overlap_shift_matches_libc) {
    for (int shift = -40; shift <= 40; shift++) {
        for (size_t n = 0; n <= 64; n += 7) {
            unsigned char mine[200];
            unsigned char ref[200];
            for (size_t i = 0; i < sizeof mine; i++) {
                mine[i] = ref[i] = (unsigned char)(i * 13u + 5u);
            }
            const size_t src = 60;
            const size_t dst = (size_t)((int)src + shift);
            CHECK_EQ_PTR(my_memmove(mine + dst, mine + src, n), mine + dst);
            memmove(ref + dst, ref + src, n);
            if (memcmp(mine, ref, sizeof mine) != 0) {
                CHECK_MEM(mine, ref, sizeof mine);
                return;
            }
        }
    }
}

TEST(disjoint_buffers) {
    const char src[] = "telemetry";
    char dst[16] = {0};
    my_memmove(dst, src, sizeof src);
    CHECK_STR(dst, "telemetry");
}
