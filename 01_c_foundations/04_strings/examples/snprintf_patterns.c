/*
 * snprintf_patterns.c - snprintf never writes more than `size` bytes, always
 * terminates when size > 0, and returns the length the full output WOULD have
 * had. That return value is how you detect truncation, and misusing it is a
 * classic overflow (exercise 04).
 */
#include <inttypes.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "emb_test.h"

TEST(return_value_reports_the_untruncated_length) {
    char buf[8];
    /* With constant arguments GCC proves the truncation at compile time
     * (-Wformat-truncation, enabled by -Wall). Silenced to show the result. */
#pragma GCC diagnostic push
#if !defined(__clang__) /* Clang 14 has no such warning */
#pragma GCC diagnostic ignored "-Wformat-truncation"
#endif
    int n = snprintf(buf, sizeof buf, "speed=%d", 12345);
#pragma GCC diagnostic pop
    CHECK_EQ(n, 11);                /* "speed=12345" needs 11 chars */
    CHECK_STR(buf, "speed=1");      /* 7 chars + '\0' */
    bool truncated = n < 0 || (size_t)n >= sizeof buf;
    CHECK(truncated);
}

TEST(measure_first_with_a_null_buffer) {
    int need = snprintf(NULL, 0, "%u,%u,%u", 100u, 2000u, 30000u);
    CHECK_EQ(need, 14);
}

TEST(appending_safely) {
    char line[16];
    size_t len = 0;
    const char *parts[] = {"alt=", "1234", ",hdg=", "270", ",spd=", "15"};
    for (size_t i = 0; i < sizeof parts / sizeof parts[0]; i++) {
        int n = snprintf(line + len, sizeof line - len, "%s", parts[i]);
        if (n < 0) {
            break;
        }
        /* Clamp: after truncation len must stop at the last valid index,
         * otherwise sizeof line - len wraps around. */
        len += (size_t)n;
        if (len >= sizeof line) {
            len = sizeof line - 1;
            break;
        }
    }
    CHECK_STR(line, "alt=1234,hdg=27");
    CHECK_EQ(strlen(line), sizeof line - 1);
}

TEST(fixed_width_types_need_inttypes_macros) {
    uint32_t ticks = 4000000000u;
    int64_t offset = -5;
    char buf[48];
    /* %u is only right if uint32_t is unsigned int; PRIu32 is right everywhere
     * (it is "u" on Linux and on arm-none-eabi... and "lu" on some MCUs). */
    snprintf(buf, sizeof buf, "%" PRIu32 " %" PRId64 " %zu", ticks, offset, sizeof buf);
    CHECK_STR(buf, "4000000000 -5 48");
}
