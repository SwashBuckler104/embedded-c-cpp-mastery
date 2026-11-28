/*
 * warnings_find_bugs.c - each test shows a real bug that one warning flag
 * catches at compile time, silenced with a scoped pragma so you can see what
 * the code actually does, next to the fixed version. The exact GCC 11
 * diagnostic is quoted for each one. This repository builds with
 *   -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion -Werror
 * so none of these bugs can reach a commit.
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "emb_test.h"

/* --- -Wshadow: "declaration of 'total' shadows a previous local" -------- */
static uint32_t sum_shadowed(const uint8_t *p, size_t n) {
    uint32_t total = 0;
    for (size_t i = 0; i < n; i++) {
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wshadow"
        uint32_t total = p[i]; /* meant total += p[i]; this declares a new one */
#pragma GCC diagnostic pop
        (void)total;
    }
    return total;
}

TEST(shadow) {
    const uint8_t d[] = {1, 2, 3};
    CHECK_EQ(sum_shadowed(d, 3), 0); /* the outer total never changed */
}

/* --- -Wconversion: "conversion from 'size_t' to 'uint8_t' may change value" */
TEST(conversion) {
    char name[300];
    memset(name, 'x', sizeof name - 1);
    name[sizeof name - 1] = '\0';
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wconversion"
    uint8_t len = strlen(name); /* 299 doesn't fit in 8 bits */
#pragma GCC diagnostic pop
    CHECK_EQ(len, 299 - 256);
    size_t right = strlen(name);
    CHECK_EQ(right, 299);
}

/* --- -Wsign-compare: "comparison of integer expressions of different signedness" */
TEST(sign_compare) {
    int remaining = -1; /* an error code from a driver */
    size_t needed = 16;
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wsign-compare"
#pragma GCC diagnostic ignored "-Wsign-conversion"
    int enough = remaining >= needed; /* -1 converts to SIZE_MAX: "enough room" */
#pragma GCC diagnostic pop
    CHECK_EQ(enough, 1);
    CHECK(!(remaining >= 0 && (size_t)remaining >= needed));
}

/* --- -Wformat: "format '%d' expects argument of type 'int', but argument 3
 *     has type 'double'" (not demonstrated at run time: it's UB to call). The
 *     fix is the matching conversion, or the <inttypes.h> macros. */
TEST(format_fixed) {
    char out[32];
    snprintf(out, sizeof out, "%.1f", 3.0);
    CHECK_STR(out, "3.0");
}

/* --- -Wimplicit-fallthrough: "this statement may fall through" ---------- */
static int mode_power(int mode) {
    int mw = 0;
    /* GCC reports the statement before the case label, so the whole switch is
     * inside the pragma. The fix is a break, or [[fallthrough]] / a
     * __attribute__((fallthrough)) when falling through is intended. */
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wimplicit-fallthrough"
    switch (mode) {
    case 0:
        mw = 10;
    case 1: /* missing break: mode 0 also gets mode 1's power */
        mw += 500;
        break;
    default:
        break;
    }
#pragma GCC diagnostic pop
    return mw;
}

TEST(implicit_fallthrough) {
    CHECK_EQ(mode_power(0), 510); /* meant 10 */
    CHECK_EQ(mode_power(1), 500);
}

/* --- -Wparentheses: "suggest parentheses around assignment used as truth value" */
TEST(parentheses) {
    int fault = 0;
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wparentheses"
    if (fault = 0) { /* assigns 0; the branch can never run */
        CHECK(false);
    }
#pragma GCC diagnostic pop
    CHECK_EQ(fault, 0);
}

/* --- -Wdouble-promotion (not in -Wall/-Wextra): "implicit conversion from
 *     'float' to 'double'". On a Cortex-M4F the FPU is single precision, so
 *     x * 2.0 calls a slow software double multiply. */
static float twice_fast(float x) { return x * 2.0f; } /* f suffix: stays float */

TEST(double_promotion_fixed) { CHECK(twice_fast(1.5f) == 3.0f); }
