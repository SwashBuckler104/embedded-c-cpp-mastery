#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "emb_test.h"

TEST(predict_promotions) {
    uint8_t a = 200, b = 100;
    uint8_t m = 0x0F;
    uint16_t s = 0xFFFF;
    int8_t neg = -1;

    char out[512];
    size_t n = 0;
    n += (size_t)snprintf(out + n, sizeof out - n, "%d\n", a + b);
    n += (size_t)snprintf(out + n, sizeof out - n, "%d\n", (uint8_t)(a + b));
    n += (size_t)snprintf(out + n, sizeof out - n, "%zu\n", sizeof(a + b));
    n += (size_t)snprintf(out + n, sizeof out - n, "%d\n", ~m);
    n += (size_t)snprintf(out + n, sizeof out - n, "%d\n", (uint8_t)~m);
    n += (size_t)snprintf(out + n, sizeof out - n, "%d\n", s + 1);
    n += (size_t)snprintf(out + n, sizeof out - n, "%d\n", (uint16_t)(s + 1));
    n += (size_t)snprintf(out + n, sizeof out - n, "%u\n", (unsigned)neg);
    n += (size_t)snprintf(out + n, sizeof out - n, "%d\n", (uint8_t)neg);
    n += (size_t)snprintf(out + n, sizeof out - n, "%zu\n", sizeof('a'));
    n += (size_t)snprintf(out + n, sizeof out - n, "%d\n", a / 3 * 3);
    n += (size_t)snprintf(out + n, sizeof out - n, "%d\n", -7 / 2);
    n += (size_t)snprintf(out + n, sizeof out - n, "%d\n", -7 % 2);
    REQUIRE(n < sizeof out);
    CHECK_ANSWER_TEXT(out);
}
