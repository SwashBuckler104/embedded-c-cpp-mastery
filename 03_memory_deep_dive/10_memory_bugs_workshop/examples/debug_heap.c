/*
 * A debug heap: what firmware uses to catch memory bugs on targets with no
 * AddressSanitizer. Every block gets a header and a trailing canary, and
 * memory is filled with recognisable patterns:
 *
 *   ┌────────────┬──────────────────────────┬────────────┐
 *   │ magic|size │ user bytes (0xCD on alloc)│ canary x 8 │
 *   └────────────┴──────────────────────────┴────────────┘
 *     on free: magic := FREED, user bytes := 0xDD, block kept in quarantine
 *
 *  - an overflow past the end destroys the canary: caught at free or check time
 *  - a second free finds the FREED magic: caught at once
 *  - a read after free sees 0xDDDDDDDD instead of plausible data: obvious in a debugger
 *  - an uninitialised read sees 0xCDCDCDCD
 *
 * Freed blocks are quarantined (never reused here), so stale pointers keep
 * pointing at the fill pattern instead of at someone else's live data.
 */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "emb_test.h"

#define MAGIC_LIVE 0xA110C8EDu
#define MAGIC_FREED 0xDEADF4EEu
#define CANARY_BYTE 0xFBu
#define CANARY_LEN 8u

typedef struct {
    uint32_t magic;
    uint32_t size;
    max_align_t align_; /* keep the user area suitably aligned */
} header_t;

static header_t *s_blocks[16]; /* every block ever handed out (live or quarantined) */
static size_t s_nblocks;
static unsigned s_errors;

static header_t *header_of(void *p) { return (header_t *)((uint8_t *)p - sizeof(header_t)); }

static void *dbg_malloc(size_t n) {
    if (s_nblocks == sizeof s_blocks / sizeof s_blocks[0]) {
        return NULL;
    }
    header_t *h = malloc(sizeof(header_t) + n + CANARY_LEN);
    if (h == NULL) {
        return NULL;
    }
    h->magic = MAGIC_LIVE;
    h->size = (uint32_t)n;
    uint8_t *user = (uint8_t *)(h + 1);
    memset(user, 0xCD, n);
    memset(user + n, CANARY_BYTE, CANARY_LEN);
    s_blocks[s_nblocks++] = h;
    return user;
}

static bool canary_ok(const header_t *h) {
    const uint8_t *c = (const uint8_t *)(h + 1) + h->size;
    for (size_t i = 0; i < CANARY_LEN; i++) {
        if (c[i] != CANARY_BYTE) {
            return false;
        }
    }
    return true;
}

static void dbg_free(void *p) {
    if (p == NULL) {
        return;
    }
    header_t *h = header_of(p);
    if (h->magic == MAGIC_FREED) {
        s_errors++; /* double free */
        return;
    }
    if (h->magic != MAGIC_LIVE || !canary_ok(h)) {
        s_errors++; /* not ours, or overrun */
    }
    h->magic = MAGIC_FREED;
    memset(p, 0xDD, h->size); /* quarantined, not returned to malloc */
}

/* Walk every block: an overrun of a block nobody freed yet is found here. */
static unsigned dbg_check_all(void) {
    unsigned bad = 0;
    for (size_t i = 0; i < s_nblocks; i++) {
        if (!canary_ok(s_blocks[i])) {
            bad++;
        }
    }
    return bad;
}

static void dbg_release_all(void) {
    for (size_t i = 0; i < s_nblocks; i++) {
        free(s_blocks[i]);
    }
    s_nblocks = 0;
    s_errors = 0;
}

TEST(fill_patterns_make_bugs_visible) {
    uint32_t *p = dbg_malloc(4 * sizeof *p);
    REQUIRE(p != NULL);
    CHECK_EQ(p[2], 0xCDCDCDCDu); /* "uninitialised" */
    p[2] = 42;
    dbg_free(p);
    CHECK_EQ(p[2], 0xDDDDDDDDu); /* "freed": in quarantine, so reading it is safe here */
    CHECK_EQ(s_errors, 0u);
    dbg_release_all();
}

TEST(overrun_and_double_free_are_caught) {
    uint8_t *a = dbg_malloc(10);
    uint8_t *b = dbg_malloc(10);
    REQUIRE(a != NULL && b != NULL);
    memset(a, 0, 11); /* one byte too many, into the canary */
    CHECK_EQ(dbg_check_all(), 1u);
    dbg_free(a);
    CHECK_EQ(s_errors, 1u);
    dbg_free(b);
    dbg_free(b); /* double free */
    CHECK_EQ(s_errors, 2u);
    dbg_release_all();
}
