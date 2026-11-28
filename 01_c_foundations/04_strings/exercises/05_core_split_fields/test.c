#include <string.h>

#include "api.h"
#include "emb_test.h"

TEST(simple_fields) {
    char line[] = "a,bb,ccc";
    char *f[8];
    CHECK_EQ(split_fields(line, ',', f, 8), 3);
    CHECK_STR(f[0], "a");
    CHECK_STR(f[1], "bb");
    CHECK_STR(f[2], "ccc");
}

TEST(empty_fields_are_kept) {
    char line[] = "GPGGA,123519,,N,,";
    char *f[8];
    CHECK_EQ(split_fields(line, ',', f, 8), 6);
    CHECK_STR(f[0], "GPGGA");
    CHECK_STR(f[1], "123519");
    CHECK_STR(f[2], "");
    CHECK_STR(f[3], "N");
    CHECK_STR(f[4], "");
    CHECK_STR(f[5], ""); /* after the trailing comma */
}

TEST(empty_line_has_one_empty_field) {
    char line[] = "";
    char *f[2] = {NULL, NULL};
    CHECK_EQ(split_fields(line, ',', f, 2), 1);
    CHECK_STR(f[0], "");
}

TEST(only_separators) {
    char line[] = ",,";
    char *f[4];
    CHECK_EQ(split_fields(line, ',', f, 4), 3);
    CHECK_STR(f[0], "");
    CHECK_STR(f[1], "");
    CHECK_STR(f[2], "");
}

TEST(more_fields_than_slots) {
    char line[] = "1;2;3;4;5";
    char *f[2];
    CHECK_EQ(split_fields(line, ';', f, 2), 5);
    CHECK_STR(f[0], "1"); /* still terminated: the line was split fully */
    CHECK_STR(f[1], "2");
}

TEST(zero_slots_just_counts) {
    char line[] = "x|y|z";
    CHECK_EQ(split_fields(line, '|', NULL, 0), 3);
}

TEST(reentrant_two_lines_interleaved) {
    char a[] = "a1,a2";
    char b[] = "b1,b2,b3";
    char *fa[4], *fb[4];
    CHECK_EQ(split_fields(a, ',', fa, 4), 2);
    CHECK_EQ(split_fields(b, ',', fb, 4), 3);
    CHECK_STR(fa[1], "a2"); /* parsing b didn't disturb a's results */
    CHECK_STR(fb[2], "b3");
}
