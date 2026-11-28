#include <stdio.h>

#include "emb_test.h"

TEST(predict_union_bytes) {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    union {
        uint32_t word;
        uint16_t halves[2];
        uint8_t bytes[4];
    } u;
    char out[256];
    size_t n = 0;
    u.word = 0x12345678u;
    n += (size_t)snprintf(out + n, sizeof out - n, "0x%02X\n", u.bytes[0]);
    n += (size_t)snprintf(out + n, sizeof out - n, "0x%02X\n", u.bytes[3]);
    n += (size_t)snprintf(out + n, sizeof out - n, "0x%04X\n", u.halves[0]);
    n += (size_t)snprintf(out + n, sizeof out - n, "0x%04X\n", u.halves[1]);
    u.bytes[0] = 0xFF;
    n += (size_t)snprintf(out + n, sizeof out - n, "0x%08X\n", (unsigned)u.word);
    uint16_t h = 0x0102;
    n += (size_t)snprintf(out + n, sizeof out - n, "%u\n", (unsigned)*(const uint8_t *)&h);
    n += (size_t)snprintf(out + n, sizeof out - n, "0x%08X\n",
                          (unsigned)__builtin_bswap32(u.word));
    (void)n;
    CHECK_ANSWER_TEXT(out);
#else
    CHECK(0 && "this exercise assumes a little-endian host");
#endif
}
