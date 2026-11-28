#include "api.h"
#include "emb_test.h"

TEST(primitives_saturate) {
    CHECK_EQ(negate(5), -5);
    CHECK_EQ(negate(INT32_MIN), INT32_MAX);
    CHECK_EQ(twice(21), 42);
    CHECK_EQ(twice(-21), -42);
    CHECK_EQ(twice(INT32_MAX), INT32_MAX);
    CHECK_EQ(twice(INT32_MIN), INT32_MIN);
    CHECK_EQ(twice(1073741824), INT32_MAX);
}

TEST(apply) {
    int32_t v[] = {1, -2, 3};
    apply_in_place(v, 3, twice);
    CHECK(v[0] == 2 && v[1] == -4 && v[2] == 6);
    apply_in_place(v, 3, NULL);
    CHECK(v[0] == 2);
    apply_in_place(v, 3, negate);
    CHECK(v[0] == -2 && v[1] == 4 && v[2] == -6);
}

TEST(lookup_by_name) {
    CHECK(op_by_name("neg") == negate);
    CHECK(op_by_name("twice") == twice);
    CHECK(op_by_name("halve") == NULL);
    unary_fn f = op_by_name("twice");
    REQUIRE(f != NULL);
    CHECK_EQ(f(8), 16);
}

TEST(compose_with_identity) {
    CHECK_EQ(compose(negate, twice, 5), -10);
    CHECK_EQ(compose(twice, negate, 5), -10);
    CHECK_EQ(compose(NULL, twice, 5), 10);
    CHECK_EQ(compose(negate, NULL, 5), -5);
    CHECK_EQ(compose(NULL, NULL, 5), 5);
}
