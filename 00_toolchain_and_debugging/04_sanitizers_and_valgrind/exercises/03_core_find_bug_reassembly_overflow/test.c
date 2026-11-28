#include <stdlib.h>
#include <string.h>

#include "api.h"
#include "emb/compiler.h"
#include "emb_test.h"

/* Exact-size buffer under ASan; a hand-checked guard region otherwise. */
#ifdef EMB_HAVE_ASAN
#define GUARD 0
#else
#define GUARD 32
#endif

static uint8_t *alloc_buf(size_t cap) {
    uint8_t *p = malloc(cap + GUARD);
    if (p == NULL) {
        abort();
    }
    memset(p, 0xA5, cap + GUARD);
    return p;
}

static bool guard_ok(const uint8_t *p, size_t cap) {
#if GUARD == 0
    (void)p;
    (void)cap;
    return true; /* ASan watches the bytes after the buffer instead */
#else
    for (size_t i = 0; i < GUARD; i++) {
        if (p[cap + i] != 0xA5) {
            return false;
        }
    }
    return true;
#endif
}

TEST(well_behaved_sender) {
    uint8_t *buf = alloc_buf(64);
    reasm_t r;
    reasm_init(&r, buf, 64);
    const uint8_t chunk[7] = {1, 2, 3, 4, 5, 6, 7};
    CHECK(reasm_start(&r, 20));
    CHECK(reasm_add(&r, chunk, 7));
    CHECK(reasm_add(&r, chunk, 7));
    CHECK(!reasm_complete(&r));
    CHECK(!reasm_add(&r, chunk, 7)); /* would exceed the announced 20 */
    CHECK(reasm_add(&r, chunk, 6));
    CHECK(reasm_complete(&r));
    CHECK(guard_ok(buf, 64));
    free(buf);
}

TEST(full_buffer_exactly) {
    uint8_t *buf = alloc_buf(64);
    reasm_t r;
    reasm_init(&r, buf, 64);
    uint8_t chunk[8];
    memset(chunk, 0x11, sizeof chunk);
    CHECK(reasm_start(&r, 64));
    for (int i = 0; i < 8; i++) {
        CHECK(reasm_add(&r, chunk, 8));
    }
    CHECK(reasm_complete(&r));
    CHECK(guard_ok(buf, 64));
    free(buf);
}

TEST(announced_length_larger_than_buffer) {
    uint8_t *buf = alloc_buf(64);
    reasm_t r;
    reasm_init(&r, buf, 64);
    uint8_t chunk[7];
    memset(chunk, 0x22, sizeof chunk);
    CHECK(!reasm_start(&r, 70)); /* refuse up front */
    for (int i = 0; i < 10; i++) {
        reasm_add(&r, chunk, 7); /* a hostile sender keeps sending anyway */
    }
    CHECK(!reasm_complete(&r));
    CHECK(guard_ok(buf, 64));
    CHECK(!reasm_start(&r, 0));
    free(buf);
}
