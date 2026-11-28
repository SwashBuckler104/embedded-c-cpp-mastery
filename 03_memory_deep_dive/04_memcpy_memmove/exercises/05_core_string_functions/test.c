#include <stdlib.h>
#include <string.h>

#include "api.h"
#include "emb_test.h"

TEST(strlen_values) {
    CHECK_EQ(my_strlen(""), 0);
    CHECK_EQ(my_strlen("a"), 1);
    CHECK_EQ(my_strlen("$GPRMC,123519"), 13);
}

TEST(strcpy_copies_terminator) {
    char dst[16];
    memset(dst, 'x', sizeof dst);
    CHECK_EQ_PTR(my_strcpy(dst, "abc"), dst);
    CHECK_STR(dst, "abc");
    CHECK_EQ(dst[4], 'x');
}

TEST(strlcpy_fits_and_truncates) {
    char dst[8];
    memset(dst, 'x', sizeof dst);
    CHECK_EQ(my_strlcpy(dst, "imu", sizeof dst), 3);
    CHECK_STR(dst, "imu");
    CHECK_EQ(my_strlcpy(dst, "barometer", sizeof dst), 9); /* >= 8: truncated */
    CHECK_STR(dst, "baromet");
    CHECK_EQ(my_strlcpy(dst, "1234567", sizeof dst), 7); /* exactly fits */
    CHECK_STR(dst, "1234567");
}

TEST(strlcpy_exact_heap_destination) {
    char *dst = malloc(4); /* ASan: writing dst[4] would be caught */
    REQUIRE(dst != NULL);
    CHECK_EQ(my_strlcpy(dst, "abcdef", 4), 6);
    CHECK_STR(dst, "abc");
    free(dst);
    char keep[2] = {'k', 'k'};
    CHECK_EQ(my_strlcpy(keep, "zz", 0), 2);
    CHECK_EQ(keep[0], 'k');
}
