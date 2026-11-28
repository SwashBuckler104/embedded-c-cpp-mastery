#include <stddef.h>
#include <stdio.h>

#include "emb_test.h"

#define DOUBLE(x) x + x
#define TRIPLE(x) (3 * (x))
#define SQ(x) ((x) * (x))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define HALF(x) ((x) / 2)
#define NEG(x) -x

TEST(predict_macro_expansion) {
    int i = 3, j = 3;
    char out[256];
    size_t n = 0;
#define EMIT(v) n += (size_t)snprintf(out + n, sizeof out - n, "%d\n", (v))
    EMIT(DOUBLE(2) * 10);
    EMIT(TRIPLE(1 + 1));
    EMIT(SQ(2 + 1));
    EMIT(36 / SQ(3));
    EMIT(MAX(i++, 2));
    EMIT(i);
    EMIT(HALF(7.0) > 3 ? 1 : 0);
    EMIT(NEG(j - 5));
    EMIT(SQ(SQ(2)));
#undef EMIT
    REQUIRE(n < sizeof out);
    CHECK_ANSWER_TEXT(out);
}
