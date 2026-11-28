#include "api.h"
#include "emb_test.h"

static void ok(const char *s, int32_t want) {
    int32_t v = 999;
    CHECK(parse_i32(s, &v));
    CHECK_EQ(v, want);
}

static void bad(const char *s) {
    int32_t v = 999;
    CHECK(!parse_i32(s, &v));
    CHECK_EQ(v, 999);
}

TEST(valid_numbers) {
    ok("0", 0);
    ok("-0", 0);
    ok("+42", 42);
    ok("007", 7);
    ok("-1", -1);
    ok("2147483647", INT32_MAX);
    ok("-2147483648", INT32_MIN);
    ok("-2147483647", -2147483647);
    ok("000000000000000000123", 123);
}

TEST(rejected_input) {
    bad("");
    bad("-");
    bad("+");
    bad(" 1");
    bad("1 ");
    bad("12a");
    bad("0x10");
    bad("--1");
    bad("+-1");
}

TEST(out_of_range) {
    bad("2147483648");
    bad("-2147483649");
    bad("4294967296");
    bad("99999999999999999999");
    bad("21474836470");
}
