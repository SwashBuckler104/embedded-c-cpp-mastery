#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "emb_test.h"

TEST(predict_string_sizes) {
    char a[] = "CAN";
    const char *p = "CAN";
    char b[10] = "CAN";
    char c[3] = "CAN";
    const char d[] = "ab\0cd";
    const char e[] = "x"
                     "yz";
    char buf[6];
    (void)a;
    (void)c;

    char out[256];
    size_t n = 0;
#define EMIT(fmt, v) n += (size_t)snprintf(out + n, sizeof out - n, fmt "\n", (v))
    EMIT("%zu", sizeof a);
    EMIT("%zu", sizeof p);
    EMIT("%zu", strlen(p));
    EMIT("%zu", sizeof b);
    EMIT("%zu", strlen(b));
    EMIT("%zu", sizeof c);
    EMIT("%zu", sizeof d);
    EMIT("%zu", strlen(d));
    EMIT("%zu", sizeof e);
    /* Truncation is the point here; GCC would prove it at compile time. */
#pragma GCC diagnostic push
#if !defined(__clang__)
#pragma GCC diagnostic ignored "-Wformat-truncation"
#endif
    EMIT("%d", snprintf(buf, sizeof buf, "%d", 1234567));
#pragma GCC diagnostic pop
    EMIT("%zu", strlen(buf));
    EMIT("%zu", sizeof "\n");
#undef EMIT
    REQUIRE(n < sizeof out);
    CHECK_ANSWER_TEXT(out);
}
