#include <stdlib.h>
#include <string.h>

#include "api.h"
#include "emb/compiler.h"
#include "emb_test.h"

/* Under ASan the buffer is allocated at its exact size, so ASan reports any
 * write past the end. Without ASan a guard region follows the buffer and the
 * tests check it by hand, so the overflow is still caught in a debug build. */
#ifdef EMB_HAVE_ASAN
#define GUARD 0
#else
#define GUARD 64
#endif

static char *alloc_buf(size_t size) {
    char *p = malloc(size + GUARD);
    if (p == NULL) {
        abort();
    }
    memset(p, '#', size + GUARD);
    return p;
}

static bool guard_intact(const char *p, size_t size) {
#if GUARD == 0
    (void)p;
    (void)size;
    return true; /* ASan watches the bytes after the buffer instead */
#else
    for (size_t i = 0; i < GUARD; i++) {
        if (p[size + i] != '#') {
            return false;
        }
    }
    return true;
#endif
}

TEST(fits) {
    motor_status_t st = {"M1", 1500, -320, 0};
    char *buf = alloc_buf(64);
    CHECK(format_status(buf, 64, &st));
    CHECK_STR(buf, "M1 rpm=1500 I=-320mA fault=0");
    CHECK(guard_intact(buf, 64));
    free(buf);
}

TEST(exactly_fits) {
    motor_status_t st = {"M1", 1500, -320, 7};
    size_t need = strlen("M1 rpm=1500 I=-320mA fault=7") + 1;
    char *buf = alloc_buf(need);
    CHECK(format_status(buf, need, &st));
    CHECK_STR(buf, "M1 rpm=1500 I=-320mA fault=7");
    CHECK(guard_intact(buf, need));
    free(buf);
}

TEST(long_name_truncates_without_overflow) {
    motor_status_t st = {"front_left_propeller_motor", 12000, 15000, 3};
    char *buf = alloc_buf(16);
    CHECK(!format_status(buf, 16, &st));
    CHECK_STR(buf, "front_left_prop"); /* 15 chars + '\0' */
    CHECK(guard_intact(buf, 16));
    free(buf);
}

TEST(truncated_in_the_middle) {
    motor_status_t st = {"M2", 12000, 15000, 3};
    char *buf = alloc_buf(12);
    CHECK(!format_status(buf, 12, &st));
    CHECK_STR(buf, "M2 rpm=1200");
    CHECK(guard_intact(buf, 12));
    free(buf);
}
