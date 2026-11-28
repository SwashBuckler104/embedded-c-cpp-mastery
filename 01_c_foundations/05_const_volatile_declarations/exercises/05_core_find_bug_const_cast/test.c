#include <string.h>

#include "api.h"
#include "emb_test.h"

TEST(caller_buffer_is_not_modified) {
    char src[] = "gps fix: 3d";
    char dst[32];
    CHECK_EQ(to_upper_copy(src, dst, sizeof dst), 11);
    CHECK_STR(dst, "GPS FIX: 3D");
    CHECK_STR(src, "gps fix: 3d");
}

TEST(string_literal_source) {
    char dst[16];
    CHECK_EQ(to_upper_copy("arm", dst, sizeof dst), 3); /* literal lives in .rodata */
    CHECK_STR(dst, "ARM");
}

TEST(truncation_and_zero_size) {
    char dst[4] = {'x', 'x', 'x', 'x'};
    CHECK_EQ(to_upper_copy("abcdef", dst, sizeof dst), 3);
    CHECK_STR(dst, "ABC");
    CHECK_EQ(to_upper_copy("abc", dst, 0), 0);
    CHECK_STR(dst, "ABC"); /* untouched */
}

TEST(non_letters_pass_through) {
    char dst[16];
    to_upper_copy("a1_Z\xE9", dst, sizeof dst);
    CHECK_STR(dst, "A1_Z\xE9"); /* bytes >= 0x80 unchanged */
}
