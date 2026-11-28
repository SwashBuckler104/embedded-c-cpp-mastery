#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "emb_test.h"

/* Every line below is a sign-mixing trap that GCC/Clang would reject under
 * -Werror. They are the point of the exercise, so the warnings are silenced
 * here and only here. */
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wsign-compare"
#pragma GCC diagnostic ignored "-Wsign-conversion"
#if defined(__clang__)
#pragma GCC diagnostic ignored "-Wtautological-unsigned-zero-compare"
#endif

TEST(predict_signed_unsigned) {
    char out[256];
    size_t n = 0;
#define EMIT(s) n += (size_t)snprintf(out + n, sizeof out - n, "%s\n", (s))

    unsigned int a = 6;
    int b = -20;
    EMIT(a + b > 6 ? ">6" : "<=6");

    int i = -1;
    unsigned int u = 1;
    EMIT(i < u ? "less" : "not less");

    int8_t s8 = -1;
    uint8_t u8 = 255;
    EMIT(s8 == u8 ? "equal" : "different");

    int32_t x = -1;
    uint32_t y = 0xFFFFFFFF;
    EMIT(x == y ? "equal" : "different");

    long l = -1;
    EMIT(l < 1u ? "less" : "not less");

    uint16_t us = 0;
    EMIT(us - 1 > 0 ? "positive" : "not positive");

    size_t len = 0;
    EMIT(len - 1 > 0 ? "positive" : "not positive");

    EMIT(strlen("ab") - strlen("abc") > 0 ? "longer" : "shorter");
#undef EMIT
    REQUIRE(n < sizeof out);
    CHECK_ANSWER_TEXT(out);
}

#pragma GCC diagnostic pop
