#include "api.h"
#include "emb_test.h"

TEST(two_different_values) {
    char out[16];
    fmt_pair(0x12, 0xAB, out, sizeof out);
    CHECK_STR(out, "0x12-0xAB");
    fmt_pair(0xAB, 0x12, out, sizeof out);
    CHECK_STR(out, "0xAB-0x12");
}

TEST(edges_and_truncation) {
    char out[16];
    fmt_pair(0x00, 0xFF, out, sizeof out);
    CHECK_STR(out, "0x00-0xFF");
    char small[6];
    fmt_pair(0x01, 0x02, small, sizeof small);
    CHECK_STR(small, "0x01-");
}
