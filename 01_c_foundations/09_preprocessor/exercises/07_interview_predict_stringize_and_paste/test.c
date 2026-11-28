#include <stddef.h>
#include <stdio.h>

#include "emb_test.h"

#define VERSION 3
#define STR(x) #x
#define XSTR(x) STR(x)
#define CAT(a, b) a##b
#define XCAT(a, b) CAT(a, b)
#define REG(n) CAT(UART, n)
#define UART1 0x40011000
#define UART2 0x40004400
#define FOO FOO + 1
#define TWICE(x) x x

TEST(predict_stringize_and_paste) {
    char out[256];
    size_t n = 0;
#define EMIT(fmt, v) n += (size_t)snprintf(out + n, sizeof out - n, fmt "\n", (v))
    EMIT("%s", STR(VERSION));
    EMIT("%s", XSTR(VERSION));
    EMIT("%s", STR(a   +   b));
    EMIT("%s", XSTR(CAT(V, ERSION)));
    EMIT("%X", REG(2));
    EMIT("%s", XSTR(XCAT(UART, 1)));
    EMIT("%s", STR("hi"));
    EMIT("%s", XSTR(FOO));
    EMIT("%s", XSTR(TWICE(VERSION)));
#undef EMIT
    REQUIRE(n < sizeof out);
    CHECK_ANSWER_TEXT(out);
}
