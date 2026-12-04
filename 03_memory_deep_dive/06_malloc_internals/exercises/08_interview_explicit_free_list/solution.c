/*
 * Solution 08 - An explicit free list
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

void *mm_malloc(size_t size);   /* 8-byte aligned payload, NULL for 0 or no fit */
void mm_free(void *p);          /* NULL is a no-op */
size_t mm_largest_free(void);   /* largest payload a single mm_malloc could return now */
size_t mm_free_list_length(void);

/* ===================== SOLUTION ===================== */

/*
 * Heap layout (implicit free list with boundary tags):
 *
 *  lo                                                                 hi
 *  | pad | prologue hdr | prologue ftr | hdr | payload ... | ftr | ... | epilogue hdr |
 *    4B      8/alloc        8/alloc       ^ block 1               (size 0, alloc)
 *
 *  Each header/footer is one 32-bit word: block size (a multiple of 8) | alloc bit.
 *  Payload pointers ("bp") are 8-byte aligned; the header is the word just before.
 *  The prologue and epilogue are permanently allocated sentinels, so coalescing
 *  never needs to special-case the heap edges.
 *
 *  Words are read and written with memcpy: the heap is a byte array, and reading
 *  it through a uint32_t lvalue would break the strict-aliasing rule.
 */
#define WSIZE 4u
#define DSIZE 8u
#define MIN_BLOCK 24u /* header + next/prev free-list pointers + footer */

static uint8_t *s_heap_lo;  /* first byte of the managed region */
static uint8_t *s_heap_hi;  /* one past the last byte */
static uint8_t *s_first_bp; /* payload pointer of the first real block */

static uint32_t get_word(const uint8_t *p) {
    uint32_t v;
    memcpy(&v, p, sizeof v);
    return v;
}
static void put_word(uint8_t *p, uint32_t v) { memcpy(p, &v, sizeof v); }
static uint32_t pack(size_t size, bool alloc) { return (uint32_t)size | (alloc ? 1u : 0u); }
static size_t size_of(const uint8_t *hdr) { return get_word(hdr) & ~(uint32_t)7u; }
static bool alloc_of(const uint8_t *hdr) { return (get_word(hdr) & 1u) != 0u; }
static uint8_t *hdrp(uint8_t *bp) { return bp - WSIZE; }
static uint8_t *next_bp(uint8_t *bp) { return bp + size_of(hdrp(bp)); }
static uint8_t *prev_bp(uint8_t *bp) { return bp - size_of(bp - DSIZE); }
/* Write matching header and footer for a block of `size` bytes at bp. */
static void set_block(uint8_t *bp, size_t size, bool alloc) {
    put_word(hdrp(bp), pack(size, alloc));
    put_word(bp + size - DSIZE, pack(size, alloc));
}

/* Block size for a request: payload + header + footer, rounded up to 8,
 * at least MIN_BLOCK. 0 means "impossibly large". */
static size_t adjust(size_t request) {
    if (request > SIZE_MAX - (DSIZE + 7u)) {
        return 0u;
    }
    const size_t asize = (request + DSIZE + 7u) & ~(size_t)7u;
    return (asize < MIN_BLOCK) ? MIN_BLOCK : asize;
}

/* Free blocks hold two pointers in their payload: next and prev in a doubly
 * linked LIFO list. Pointers are stored with memcpy (the heap is a byte array). */
#define PSIZE sizeof(uint8_t *)
static uint8_t *s_free_head;

static uint8_t *get_ptr(const uint8_t *p) {
    uint8_t *v;
    memcpy(&v, p, sizeof v);
    return v;
}
static void put_ptr(uint8_t *p, uint8_t *v) { memcpy(p, &v, sizeof v); }
static uint8_t *next_free(const uint8_t *bp) { return get_ptr(bp); }
static uint8_t *prev_free(const uint8_t *bp) { return get_ptr(bp + PSIZE); }

static void list_insert(uint8_t *bp) { /* push at the front: LIFO */
    put_ptr(bp, s_free_head);
    put_ptr(bp + PSIZE, NULL);
    if (s_free_head != NULL) {
        put_ptr(s_free_head + PSIZE, bp);
    }
    s_free_head = bp;
}

static void list_remove(uint8_t *bp) {
    uint8_t *n = next_free(bp);
    uint8_t *p = prev_free(bp);
    if (p != NULL) {
        put_ptr(p, n);
    } else {
        s_free_head = n;
    }
    if (n != NULL) {
        put_ptr(n + PSIZE, p);
    }
}

/* mem: 8-byte aligned, len: multiple of 8, 32 <= len <= 4 GiB. false otherwise. */
bool mm_init(void *mem, size_t len) {
    if (mem == NULL || ((uintptr_t)mem & 7u) != 0u || len < 40u || (len & 7u) != 0u ||
        len > UINT32_MAX) {
        return false;
    }
    s_heap_lo = mem;
    s_heap_hi = s_heap_lo + len;
    put_word(s_heap_lo, 0u);
    put_word(s_heap_lo + WSIZE, pack(DSIZE, true));
    put_word(s_heap_lo + 2u * WSIZE, pack(DSIZE, true));
    s_first_bp = s_heap_lo + 4u * WSIZE;
    set_block(s_first_bp, len - 4u * WSIZE, false);
    put_word(s_heap_hi - WSIZE, pack(0u, true));
    s_free_head = NULL;
    list_insert(s_first_bp);
    return true;
}

/* First fit over the FREE LIST only: cost is proportional to free blocks,
 * not to all blocks. */
static uint8_t *find_fit(size_t asize) {
    for (uint8_t *bp = s_free_head; bp != NULL; bp = next_free(bp)) {
        if (size_of(hdrp(bp)) >= asize) {
            return bp;
        }
    }
    return NULL;
}

static void place(uint8_t *bp, size_t asize) {
    const size_t csize = size_of(hdrp(bp));
    list_remove(bp);
    if (csize - asize >= MIN_BLOCK) {
        set_block(bp, asize, true);
        uint8_t *rest = next_bp(bp);
        set_block(rest, csize - asize, false);
        list_insert(rest);
    } else {
        set_block(bp, csize, true);
    }
}

static uint8_t *coalesce(uint8_t *bp) {
    const bool prev_alloc = alloc_of(bp - DSIZE);
    const bool next_alloc = alloc_of(hdrp(next_bp(bp)));
    size_t size = size_of(hdrp(bp));
    if (!next_alloc) {
        uint8_t *n = next_bp(bp);
        list_remove(n);
        size += size_of(hdrp(n));
    }
    if (!prev_alloc) {
        uint8_t *p = prev_bp(bp);
        list_remove(p);
        size += size_of(hdrp(p));
        bp = p;
    }
    set_block(bp, size, false);
    list_insert(bp);
    return bp;
}

void *mm_malloc(size_t size) {
    if (size == 0u || s_first_bp == NULL) {
        return NULL;
    }
    const size_t asize = adjust(size);
    if (asize == 0u) {
        return NULL;
    }
    uint8_t *bp = find_fit(asize);
    if (bp == NULL) {
        return NULL;
    }
    place(bp, asize);
    return bp;
}

void mm_free(void *p) {
    if (p == NULL) {
        return;
    }
    uint8_t *bp = p;
    set_block(bp, size_of(hdrp(bp)), false);
    (void)coalesce(bp);
}

size_t mm_largest_free(void) {
    size_t best = 0;
    for (uint8_t *bp = s_free_head; bp != NULL; bp = next_free(bp)) {
        if (size_of(hdrp(bp)) - DSIZE > best) {
            best = size_of(hdrp(bp)) - DSIZE;
        }
    }
    return best;
}

size_t mm_free_list_length(void) {
    size_t n = 0;
    for (uint8_t *bp = s_free_head; bp != NULL; bp = next_free(bp)) {
        n++;
    }
    return n;
}

size_t mm_free_block_count(void) {
    size_t n = 0;
    for (uint8_t *bp = s_first_bp; size_of(hdrp(bp)) > 0u; bp = next_bp(bp)) {
        n += alloc_of(hdrp(bp)) ? 0u : 1u;
    }
    return n;
}

/* ============ CHECKS (same as exercise.c) ============ */

static int failures = 0;

static int check(int ok, int line) {
    if (!ok) {
        printf("      line %d: check failed\n", line);
        failures++;
    }
    return ok;
}

static int check_eq(uintmax_t got, uintmax_t want, int line) {
    if (got != want) {
        printf("      line %d: got %jd, expected %jd\n", line, (intmax_t)got, (intmax_t)want);
        failures++;
        return 0;
    }
    return 1;
}

static int check_ptr(const void *got, const void *want, int line) {
    if (got != want) {
        printf("      line %d: pointer is %p, expected %p\n", line, got, want);
        failures++;
        return 0;
    }
    return 1;
}

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

static _Alignas(8) uint8_t s_heap[8192];

static void test_list_tracks_every_free_block(void) {
    if (!check(mm_init(s_heap, sizeof s_heap), __LINE__)) return;
    check_eq((uintmax_t)mm_free_list_length(), 1, __LINE__);
    void *live[48] = {0};
    unsigned seed = 11u;
    for (int step = 0; step < 6000; step++) {
        seed = seed * 1103515245u + 12345u;
        const size_t slot = (seed >> 16) % 48u;
        if (live[slot] != NULL) {
            mm_free(live[slot]);
            live[slot] = NULL;
        } else {
            live[slot] = mm_malloc(1u + (seed >> 8) % 150u);
            if (live[slot] != NULL) {
                memset(live[slot], (int)slot, 1);
            }
        }
        if (mm_free_list_length() != mm_free_block_count()) {
            check_eq((uintmax_t)mm_free_list_length(), (uintmax_t)mm_free_block_count(), __LINE__);
            return;
        }
    }
    for (size_t s = 0; s < 48; s++) {
        mm_free(live[s]);
    }
    check_eq((uintmax_t)mm_free_list_length(), 1, __LINE__);
    check_eq((uintmax_t)mm_largest_free(), (uintmax_t)(sizeof s_heap - 24), __LINE__);
}

static void test_lifo_reuse_of_most_recently_freed(void) {
    if (!check(mm_init(s_heap, sizeof s_heap), __LINE__)) return;
    uint8_t *a = mm_malloc(64);
    uint8_t *g1 = mm_malloc(8);
    uint8_t *b = mm_malloc(64);
    uint8_t *g2 = mm_malloc(8);
    if (!check(a && g1 && b && g2, __LINE__)) return;
    mm_free(a);
    mm_free(b);                     /* b is now at the front of the list */
    check_ptr(mm_malloc(64), b, __LINE__); /* an address-ordered heap walk would return a */
    check_ptr(mm_malloc(64), a, __LINE__);
}

static void test_minimum_block_holds_two_pointers(void) {
    if (!check(mm_init(s_heap, sizeof s_heap), __LINE__)) return;
    uint8_t *a = mm_malloc(1);
    uint8_t *b = mm_malloc(1);
    if (!check(a && b, __LINE__)) return;
    check_eq((uintmax_t)(b - a), 24, __LINE__); /* 4 + 16 (two pointers) + 4 */
}

int main(void) {
    run("list tracks every free block", test_list_tracks_every_free_block);
    run("lifo reuse of most recently freed", test_lifo_reuse_of_most_recently_freed);
    run("minimum block holds two pointers", test_minimum_block_holds_two_pointers);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
