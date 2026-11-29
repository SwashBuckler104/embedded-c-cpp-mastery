#include <limits.h>
#include <stdio.h>
#include <string.h>

#include "api.h"
#include "emb_test.h"

/* Compare against the C library for everything both support. */
#define SAME(...)                                                    \
    do {                                                             \
        char mine[64], libc[64];                                     \
        const int a = mini_snprintf(mine, sizeof mine, __VA_ARGS__); \
        const int b = snprintf(libc, sizeof libc, __VA_ARGS__);      \
        CHECK_EQ(a, b);                                              \
        CHECK_STR(mine, libc);                                       \
    } while (0)

TEST(conversions_match_the_library) {
    SAME("plain text");
    SAME("%d %i %u", 42, -7, 4000000000u);
    SAME("%d|%d", INT_MIN, INT_MAX);
    SAME("%x %X %x", 0xBEEFu, 0xbeefu, 0u);
    SAME("%c%c%c", 'a', 'B', '9');
    SAME("[%s] [%s]", "motor", "");
    SAME("100%%");
    SAME("%08x|%5d|%02u|%05d|%3d", 0x1234u, 42, 7u, -42, -1234);
    SAME("%0d|%1d|%4x", 5, 0, 0xABCDEu);
    SAME("t=%u.%03u s", 12u, 5u);
}

static int call_v(char *buf, size_t cap, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    const int n = mini_vsnprintf(buf, cap, fmt, ap);
    va_end(ap);
    return n;
}

/* call_v has no format attribute, so these deliberately odd formats compile without -Wformat
 * errors; the attributed mini_snprintf would (rightly) reject them at compile time. */
TEST(null_string_and_unknown_sequences) {
    char buf[32];
    CHECK_EQ(call_v(buf, sizeof buf, "[%s]", (const char *)NULL), 8);
    CHECK_STR(buf, "[(null)]");
    CHECK_EQ(call_v(buf, sizeof buf, "a%qb%"), 5);
    CHECK_STR(buf, "a%qb%");
    CHECK_EQ(call_v(buf, sizeof buf, "%5q"), 3);
    CHECK_STR(buf, "%5q");
}

TEST(truncation) {
    char buf[8];
    memset(buf, '#', sizeof buf);
    CHECK_EQ(mini_snprintf(buf, sizeof buf, "speed=%d rpm", 12345), 15);
    CHECK_STR(buf, "speed=1");
    CHECK_EQ(mini_snprintf(buf, 1, "abc"), 3);
    CHECK_STR(buf, "");
    buf[0] = 'Z';
    CHECK_EQ(mini_snprintf(buf, 0, "abc%d", 1), 4);
    CHECK_EQ(buf[0], 'Z'); /* cap 0: nothing written at all */
}
