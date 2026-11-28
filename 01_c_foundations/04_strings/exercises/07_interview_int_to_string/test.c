#include <string.h>

#include "api.h"
#include "emb_test.h"

static const char *conv(int32_t v, unsigned base) {
    static char buf[40];
    memset(buf, '#', sizeof buf);
    buf[sizeof buf - 1] = '\0'; /* keep it a string even if nothing is written */
    int n = i32_to_str(v, base, buf, sizeof buf);
    CHECK(n >= 0);
    if (n < 0) {
        return "(failed)";
    }
    CHECK_EQ((size_t)n, strlen(buf));
    return buf;
}

TEST(decimal) {
    CHECK_STR(conv(0, 10), "0");
    CHECK_STR(conv(7, 10), "7");
    CHECK_STR(conv(-7, 10), "-7");
    CHECK_STR(conv(1234567, 10), "1234567");
    CHECK_STR(conv(INT32_MAX, 10), "2147483647");
    CHECK_STR(conv(INT32_MIN, 10), "-2147483648");
}

TEST(other_bases) {
    CHECK_STR(conv(255, 16), "ff");
    CHECK_STR(conv(-255, 16), "-ff");
    CHECK_STR(conv(5, 2), "101");
    CHECK_STR(conv(INT32_MIN, 2), "-10000000000000000000000000000000");
    CHECK_STR(conv(INT32_MIN, 16), "-80000000");
    CHECK_STR(conv(64, 8), "100");
    CHECK_STR(conv(35, 12), "2b");
}

TEST(exact_fit_and_too_small) {
    char buf[5];
    memset(buf, '#', sizeof buf);
    CHECK_EQ(i32_to_str(-123, 10, buf, 5), 4); /* "-123" + '\0' fits exactly */
    CHECK_STR(buf, "-123");
    memset(buf, '#', sizeof buf);
    CHECK_EQ(i32_to_str(12345, 10, buf, 5), -1);
    CHECK_EQ(buf[0], '#'); /* untouched */
    CHECK_EQ(i32_to_str(0, 10, buf, 1), -1);
    CHECK_EQ(i32_to_str(0, 10, buf, 0), -1);
}

TEST(invalid_base) {
    char buf[8] = "keep";
    CHECK_EQ(i32_to_str(10, 1, buf, sizeof buf), -1);
    CHECK_EQ(i32_to_str(10, 17, buf, sizeof buf), -1);
    CHECK_STR(buf, "keep");
}
