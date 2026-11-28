#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "emb_test.h"

TEST(predict_q_values) {
    char out[256];
    size_t n = 0;
#define EMIT(v) n += (size_t)snprintf(out + n, sizeof out - n, "%d\n", (int)(v))
    EMIT((int16_t)(0.25 * 32768));
    EMIT((int16_t)(-2.5 * 256));
    EMIT((int32_t)(0.001 * 65536));
    EMIT(24576 * 1000 / 32768);
    EMIT((16384 * 16384) >> 15);
    EMIT(0x0180 * 1000 / 256);
    EMIT((int)(32767 * 1000000LL / 32768));
    EMIT((int)(((long long)65536 * 65536) >> 16));
    EMIT(384 + 16384);
    EMIT(16768 * 1000 / 256);
#undef EMIT
    REQUIRE(n < sizeof out);
    CHECK_ANSWER_TEXT(out);
}
