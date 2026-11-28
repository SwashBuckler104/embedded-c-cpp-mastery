#include "api.h"
#include "emb_test.h"

TEST(add) {
    CHECK(!add_overflows(1, 2));
    CHECK(!add_overflows(INT32_MAX, 0));
    CHECK(!add_overflows(INT32_MAX - 1, 1));
    CHECK(add_overflows(INT32_MAX, 1));
    CHECK(add_overflows(INT32_MIN, -1));
    CHECK(!add_overflows(INT32_MIN, 0));
    CHECK(add_overflows(2000000000, 2000000000));
    CHECK(!add_overflows(INT32_MIN, INT32_MAX));
}

TEST(negate) {
    CHECK(negate_overflows(INT32_MIN));
    CHECK(!negate_overflows(INT32_MIN + 1));
    CHECK(!negate_overflows(0));
    CHECK(!negate_overflows(INT32_MAX));
}

TEST(doubling) {
    CHECK(!doubling_overflows(1073741823));  /* 2^30 - 1 */
    CHECK(doubling_overflows(1073741824));   /* 2^30 */
    CHECK(!doubling_overflows(-1073741824)); /* -2^30: 2x is INT32_MIN, fits */
    CHECK(doubling_overflows(-1073741825));
    CHECK(!doubling_overflows(0));
}
