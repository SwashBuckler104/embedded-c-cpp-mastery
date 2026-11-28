#include <stddef.h>
#include <stdio.h>

#include "emb_test.h"

TEST(predict_side_effects) {
    char out[256];
    size_t len = 0;
#define EMIT(...) len += (size_t)snprintf(out + len, sizeof out - len, __VA_ARGS__)
    int i = 0, j = 0, k;

    if (i++ || j++) {
    }
    EMIT("%d %d\n", i, j);

    if (i++ || j++) {
    }
    EMIT("%d %d\n", i, j);

    if (--i && j--) {
    }
    EMIT("%d %d\n", i, j);

    k = (i++, j++, i + j);
    EMIT("%d %d %d\n", i, j, k);

    k = i > j ? i++ : j++;
    EMIT("%d %d %d\n", i, j, k);

    int n = 4, loops = 0;
    while (n-- > 0) {
        loops++;
    }
    EMIT("%d %d\n", loops, n);

    n = 4;
    loops = 0;
    while (--n > 0) {
        loops++;
    }
    EMIT("%d %d\n", loops, n);

    /* Line 8, k = *p++ + *p, is undefined behaviour and deliberately not run. */
    EMIT("undefined\n");
#undef EMIT
    REQUIRE(len < sizeof out);
    CHECK_ANSWER_TEXT(out);
}
