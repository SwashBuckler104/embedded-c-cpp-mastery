#include <stddef.h>

#include "api.h"
#include "emb_test.h"

TEST(plain_and_trimmed) {
    char a[] = "rate=100";
    char *k = NULL, *v = NULL;
    CHECK_EQ(parse_kv(a, &k, &v), KV_OK);
    CHECK_STR(k, "rate");
    CHECK_STR(v, "100");

    char b[] = " \t max_speed = 2.5   # m/s";
    CHECK_EQ(parse_kv(b, &k, &v), KV_OK);
    CHECK_STR(k, "max_speed");
    CHECK_STR(v, "2.5");
}

TEST(value_with_spaces_and_empty_value) {
    char a[] = "label = front left  ";
    char *k = NULL, *v = NULL;
    CHECK_EQ(parse_kv(a, &k, &v), KV_OK);
    CHECK_STR(v, "front left");

    char b[] = "imu.offset =";
    CHECK_EQ(parse_kv(b, &k, &v), KV_OK);
    CHECK_STR(k, "imu.offset");
    CHECK_STR(v, "");
}

TEST(only_first_equals_splits) {
    char a[] = "expr = a=b";
    char *k = NULL, *v = NULL;
    CHECK_EQ(parse_kv(a, &k, &v), KV_OK);
    CHECK_STR(k, "expr");
    CHECK_STR(v, "a=b");
}

TEST(blank_lines) {
    char *k = NULL, *v = NULL;
    char a[] = "";
    char b[] = "   \t ";
    char c[] = "# just a comment";
    char d[] = "   # indented comment = with equals";
    CHECK_EQ(parse_kv(a, &k, &v), KV_BLANK);
    CHECK_EQ(parse_kv(b, &k, &v), KV_BLANK);
    CHECK_EQ(parse_kv(c, &k, &v), KV_BLANK);
    CHECK_EQ(parse_kv(d, &k, &v), KV_BLANK);
    CHECK(k == NULL && v == NULL);
}

TEST(errors) {
    char *k = NULL, *v = NULL;
    char a[] = "no equals here";
    char b[] = "value # = in comment only";
    char c[] = " = 5";
    char d[] = "bad key = 1";
    char e[] = "k-ey = 1";
    CHECK_EQ(parse_kv(a, &k, &v), KV_NO_EQUALS);
    CHECK_EQ(parse_kv(b, &k, &v), KV_NO_EQUALS);
    CHECK_EQ(parse_kv(c, &k, &v), KV_BAD_KEY);
    CHECK_EQ(parse_kv(d, &k, &v), KV_BAD_KEY);
    CHECK_EQ(parse_kv(e, &k, &v), KV_BAD_KEY);
    CHECK(k == NULL && v == NULL);
}
