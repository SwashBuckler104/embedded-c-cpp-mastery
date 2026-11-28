#include <stddef.h>
#include <stdio.h>

#include "emb_test.h"

/* These lines are precedence traps on purpose; the warnings that would
 * normally stop them are silenced for this file only. */
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wparentheses"
#if defined(__clang__)
#pragma GCC diagnostic ignored "-Wshift-op-parentheses"
#pragma GCC diagnostic ignored "-Wbitwise-op-parentheses"
#endif

TEST(predict_precedence) {
    unsigned s = 0x06, a = 3, b = 5;
    int i = 10;
    char out[256];
    size_t n = 0;
#define EMIT(fmt, v) n += (size_t)snprintf(out + n, sizeof out - n, fmt "\n", (v))
    EMIT("%u", s & 0x04 == 0x04);
    EMIT("%u", (s & 0x04) == 0x04);
    EMIT("%u", 1u << 2 + 1);
    EMIT("%u", a + b ? 100u : 200u);
    EMIT("%d", 1 + 2 * 3 % 4);
    EMIT("%d", !i + 1);
    EMIT("%d", !!i);
    EMIT("%d", a < b == 1);
    EMIT("%u", ~0u >> 28);
    EMIT("%d", (i++, i * 2));
    EMIT("%u", a | b & 1u);
    EMIT("%d", -i / 4 * 4);
    EMIT("%d", 7 > 3 > 1);
#undef EMIT
    REQUIRE(n < sizeof out);
    CHECK_ANSWER_TEXT(out);
}

#pragma GCC diagnostic pop
