#include "api.h"
#include "emb_test.h"

TEST(odd_and_even_lengths) {
    char a[] = "abc";
    str_reverse(a);
    CHECK_STR(a, "cba");
    char b[] = "abcd";
    str_reverse(b);
    CHECK_STR(b, "dcba");
}

TEST(empty_and_single) {
    char e[] = "";
    str_reverse(e);
    CHECK_STR(e, "");
    char one[] = "x";
    str_reverse(one);
    CHECK_STR(one, "x");
}

TEST(only_up_to_terminator) {
    char s[16] = "ab";
    s[5] = 'Z'; /* bytes after the terminator must be untouched */
    str_reverse(s);
    CHECK_STR(s, "ba");
    CHECK_EQ(s[5], 'Z');
}

TEST(reverse_twice_is_identity) {
    char s[] = "$GPGGA,123519,4807.038,N";
    str_reverse(s);
    CHECK_STR(s, "N,830.7084,915321,AGGPG$");
    str_reverse(s);
    CHECK_STR(s, "$GPGGA,123519,4807.038,N");
}
