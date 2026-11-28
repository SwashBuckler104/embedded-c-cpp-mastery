#include <stdlib.h>
#include <string.h>

#include "api.h"
#include "emb_test.h"

/* Heap copy of exactly n bytes, so ASan flags any read past the end. */
static uint8_t *exact(const uint8_t *src, size_t n) {
    uint8_t *p = malloc(n ? n : 1);
    if (p == NULL) {
        abort();
    }
    if (n != 0) {
        memcpy(p, src, n); /* memcpy with a NULL source is UB even for n == 0 */
    }
    return p;
}

TEST(reads_fields_in_order) {
    const uint8_t pkt[] = {0x7E, 0x12, 0x34, 0xDE, 0xAD, 0xBE, 0xEF, 0x01};
    uint8_t *b = exact(pkt, sizeof pkt);
    cursor_t c = {b, b + sizeof pkt, false};
    CHECK_EQ(cur_u8(&c), 0x7E);
    CHECK_EQ(cur_be16(&c), 0x1234);
    CHECK_EQ(cur_be32(&c), 0xDEADBEEFu);
    CHECK_EQ(cur_u8(&c), 0x01);
    CHECK(!c.error);
    CHECK_EQ_PTR(c.pos, c.end);
    free(b);
}

TEST(short_read_sets_error_and_does_not_advance) {
    const uint8_t pkt[] = {0xAA, 0xBB, 0xCC};
    uint8_t *b = exact(pkt, sizeof pkt);
    cursor_t c = {b, b + sizeof pkt, false};
    CHECK_EQ(cur_u8(&c), 0xAA);
    CHECK_EQ(cur_be32(&c), 0); /* only 2 bytes left */
    CHECK(c.error);
    CHECK_EQ_PTR(c.pos, b + 1);
    free(b);
}

TEST(error_is_sticky) {
    const uint8_t pkt[] = {0x01};
    uint8_t *b = exact(pkt, sizeof pkt);
    cursor_t c = {b, b + sizeof pkt, false};
    CHECK_EQ(cur_be16(&c), 0);
    CHECK(c.error);
    CHECK_EQ(cur_u8(&c), 0); /* a byte is available, but the error sticks */
    CHECK_EQ_PTR(c.pos, b);
    free(b);
}

TEST(empty_buffer) {
    uint8_t *b = exact(NULL, 0);
    cursor_t c = {b, b, false};
    CHECK_EQ(cur_u8(&c), 0);
    CHECK(c.error);
    free(b);
}

TEST(high_bit_values) {
    const uint8_t pkt[] = {0xFF, 0xFF, 0x80, 0x00, 0x00, 0x01};
    uint8_t *b = exact(pkt, sizeof pkt);
    cursor_t c = {b, b + sizeof pkt, false};
    CHECK_EQ(cur_be16(&c), 0xFFFF);
    CHECK_EQ(cur_be32(&c), 0x80000001u);
    CHECK(!c.error);
    free(b);
}
