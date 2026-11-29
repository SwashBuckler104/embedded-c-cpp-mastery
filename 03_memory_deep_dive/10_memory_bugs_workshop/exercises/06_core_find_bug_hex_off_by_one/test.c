#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "api.h"
#include "emb/compiler.h"
#include "emb_test.h"

/* ---- guarded buffers: exact-size under ASan (it reports any overrun), otherwise followed by
 * guard bytes that the test checks ---- */
#define GUARD_LEN 32u
#define GUARD_BYTE 0xA5u

static uint8_t *guarded_alloc(size_t n) {
#ifdef EMB_HAVE_ASAN
    return malloc(n == 0u ? 1u : n);
#else
    uint8_t *p = malloc(n + GUARD_LEN);
    if (p != NULL) {
        memset(p + n, GUARD_BYTE, GUARD_LEN);
    }
    return p;
#endif
}

static int guard_intact(const uint8_t *p, size_t n) {
#ifdef EMB_HAVE_ASAN
    (void)p;
    (void)n;
    return 1; /* an overrun would already have stopped the test with a report */
#else
    for (size_t i = 0; i < GUARD_LEN; i++) {
        if (p[n + i] != GUARD_BYTE) {
            return 0;
        }
    }
    return 1;
#endif
}
/* ---- end of guarded buffers ---- */

static const uint8_t kFrame[4] = {0x0A, 0x1B, 0xFF, 0x00};

TEST(fits_exactly) {
    uint8_t *buf = guarded_alloc(9);
    REQUIRE(buf != NULL);
    CHECK_EQ(to_hex(kFrame, 4, (char *)buf, 9), 8);
    CHECK_STR((char *)buf, "0A1BFF00");
    CHECK(guard_intact(buf, 9));
    free(buf);
}

TEST(one_byte_short_is_refused) {
    uint8_t *buf = guarded_alloc(8);
    REQUIRE(buf != NULL);
    CHECK_EQ(to_hex(kFrame, 4, (char *)buf, 8), -1);
    CHECK(guard_intact(buf, 8));
    free(buf);
}

TEST(empty_input) {
    uint8_t *buf = guarded_alloc(1);
    REQUIRE(buf != NULL);
    CHECK_EQ(to_hex(kFrame, 0, (char *)buf, 1), 0);
    CHECK_STR((char *)buf, "");
    CHECK(guard_intact(buf, 1));
    CHECK_EQ(to_hex(kFrame, 0, (char *)buf, 0), -1);
    CHECK(guard_intact(buf, 1));
    free(buf);
}
