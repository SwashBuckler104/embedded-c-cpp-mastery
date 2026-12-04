/*
 * debug_heap.c - catching memory bugs without ASan: headers, canaries and fill patterns
 *
 * What firmware uses on targets with no AddressSanitizer. Every block gets a
 * header and a trailing canary, and memory is filled with recognisable
 * patterns:
 *
 *   +------------+----------------------------+------------+
 *   | magic|size | user bytes (0xCD on alloc) | canary x 8 |
 *   +------------+----------------------------+------------+
 *     on free: magic := FREED, user bytes := 0xDD, block kept in quarantine
 *
 *  - an overflow past the end destroys the canary: caught at free or check time
 *  - a second free finds the FREED magic: caught at once
 *  - a read after free sees 0xDDDDDDDD instead of plausible data: obvious in a debugger
 *  - an uninitialised read sees 0xCDCDCDCD
 *
 * Freed blocks are quarantined (never reused here), so stale pointers keep
 * pointing at the fill pattern instead of at someone else's live data.
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g debug_heap.c -o debug_heap && ./debug_heap
 */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAGIC_LIVE 0xA110C8EDu
#define MAGIC_FREED 0xDEADF4EEu
#define CANARY_BYTE 0xFBu
#define CANARY_LEN 8u

typedef struct {
    uint32_t magic;
    uint32_t size;
    /* keeps the user area suitably aligned for any type */
    max_align_t align_;
} header_t;

/* every block ever handed out (live or quarantined) */
static header_t *s_blocks[16];
static size_t s_nblocks;
static unsigned s_errors;

static header_t *header_of(void *p) {
    return (header_t *)((uint8_t *)p - sizeof(header_t));
}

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
        /* double free */
        s_errors++;
        return;
    }
    if (h->magic != MAGIC_LIVE || !canary_ok(h)) {
        /* not ours, or overrun */
        s_errors++;
    }
    h->magic = MAGIC_FREED;
    /* quarantined: not given back to malloc */
    memset(p, 0xDD, h->size);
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

int main(void) {
    printf("--- 1. Fill patterns make bugs visible ---\n");
    uint32_t *p = dbg_malloc(4 * sizeof *p);
    if (p == NULL) {
        return 1;
    }
    printf("p[2] before any write: 0x%08X  (uninitialised: the alloc pattern)\n",
           (unsigned)p[2]);
    p[2] = 42;
    dbg_free(p);
    /* p is in quarantine, so this read is safe here; in real code it is the bug */
    printf("p[2] after free:       0x%08X  (stale pointer: the free pattern)\n",
           (unsigned)p[2]);
    printf("errors so far: %u\n", s_errors);
    dbg_release_all();

    printf("\n--- 2. Overruns and double frees are caught ---\n");
    uint8_t *a = dbg_malloc(10);
    uint8_t *b = dbg_malloc(10);
    if (a == NULL || b == NULL) {
        return 1;
    }
    /* one byte too many, into a's canary */
    memset(a, 0, 11);
    printf("dbg_check_all() finds %u damaged block  (before anyone frees it)\n",
           dbg_check_all());
    dbg_free(a);
    printf("errors after free(a):        %u  (the canary is damaged)\n", s_errors);
    dbg_free(b);
    dbg_free(b);
    printf("errors after free(b) twice:  %u  (the second free saw the FREED magic)\n",
           s_errors);
    dbg_release_all();
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. Fill patterns make bugs visible ---
 *   p[2] before any write: 0xCDCDCDCD  (uninitialised: the alloc pattern)
 *   p[2] after free:       0xDDDDDDDD  (stale pointer: the free pattern)
 *   errors so far: 0
 *
 *   --- 2. Overruns and double frees are caught ---
 *   dbg_check_all() finds 1 damaged block  (before anyone frees it)
 *   errors after free(a):        1  (the canary is damaged)
 *   errors after free(b) twice:  2  (the second free saw the FREED magic)
 */
