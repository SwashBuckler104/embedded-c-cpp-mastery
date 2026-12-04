/*
 * Exercise 04 - core (30-40 min, allocator part 2) - Immediate coalescing with boundary tags
 *
 * Part 1's allocator never merges free neighbours. After a few alloc/free cycles the heap is
 * full of small holes, and a large request fails even though plenty of memory is free in total.
 * That's external fragmentation. Fix it: when a block is freed, merge it with a free
 * predecessor and/or successor. Everything else is given.
 *
 *      case 1: [alloc][FREE][alloc]   nothing to merge
 *      case 2: [alloc][FREE][free ]   merge with next
 *      case 3: [free ][FREE][alloc]   merge with previous
 *      case 4: [free ][FREE][free ]   merge all three
 *
 * The footer (boundary tag) is what makes looking backwards O(1). The previous block's footer
 * is the word just before this block's header, and it holds that block's size and allocation
 * bit.
 *
 *     static uint8_t *coalesce(uint8_t *bp);   // TODO: returns the merged block
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

void *mm_malloc(size_t size);   /* 8-byte aligned payload, NULL for 0 or no fit */
void mm_free(void *p);          /* NULL is a no-op */
size_t mm_largest_free(void);   /* largest payload a single mm_malloc could return now */

/* ===================== YOUR CODE ===================== */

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
#define MIN_BLOCK 16u /* header + 8-byte payload + footer */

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

/* mem: 8-byte aligned, len: multiple of 8, 32 <= len <= 4 GiB. false otherwise. */
bool mm_init(void *mem, size_t len) {
    if (mem == NULL || ((uintptr_t)mem & 7u) != 0u || len < 32u || (len & 7u) != 0u ||
        len > UINT32_MAX) {
        return false;
    }
    s_heap_lo = mem;
    s_heap_hi = s_heap_lo + len;
    put_word(s_heap_lo, 0u);                          /* alignment padding */
    put_word(s_heap_lo + WSIZE, pack(DSIZE, true));   /* prologue header */
    put_word(s_heap_lo + 2u * WSIZE, pack(DSIZE, true)); /* prologue footer */
    s_first_bp = s_heap_lo + 4u * WSIZE;
    set_block(s_first_bp, len - 4u * WSIZE, false);   /* one big free block */
    put_word(s_heap_hi - WSIZE, pack(0u, true));      /* epilogue header */
    return true;
}

/* First fit: the first free block that is large enough. */
static uint8_t *find_fit(size_t asize) {
    for (uint8_t *bp = s_first_bp; size_of(hdrp(bp)) > 0u; bp = next_bp(bp)) {
        if (!alloc_of(hdrp(bp)) && size_of(hdrp(bp)) >= asize) {
            return bp;
        }
    }
    return NULL;
}

/* Allocate asize bytes from free block bp, splitting off the remainder if it
 * can hold a minimum-size block. */
static void place(uint8_t *bp, size_t asize) {
    const size_t csize = size_of(hdrp(bp));
    if (csize - asize >= MIN_BLOCK) {
        set_block(bp, asize, true);
        set_block(next_bp(bp), csize - asize, false);
    } else {
        set_block(bp, csize, true);
    }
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

/* TODO: merge bp with its free neighbours (4 cases) and return the merged
 * block. Use the previous block's footer (just before bp's header) to look
 * backwards in O(1). */
static uint8_t *coalesce(uint8_t *bp) {
    (void)prev_bp;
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
    if (s_first_bp == NULL) {
        return 0;
    }
    for (uint8_t *bp = s_first_bp; size_of(hdrp(bp)) > 0u; bp = next_bp(bp)) {
        if (!alloc_of(hdrp(bp)) && size_of(hdrp(bp)) - DSIZE > best) {
            best = size_of(hdrp(bp)) - DSIZE; /* payload capacity */
        }
    }
    return best;
}

/* ============ CHECKS (no need to edit below) ============ */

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

static _Alignas(8) uint8_t s_heap[4096];

/* Random alloc/free with content checks: catches overlapping blocks. */
static void stress(uint8_t *heap, size_t len, unsigned seed_init) {
    if (!check(mm_init(heap, len), __LINE__)) return;
    void *live[32] = {0};
    size_t sizes[32] = {0};
    unsigned seed = seed_init;
    for (int step = 0; step < 4000; step++) {
        seed = seed * 1103515245u + 12345u;
        const size_t slot = (seed >> 16) % 32u;
        if (live[slot] != NULL) {
            const uint8_t tag = (uint8_t)slot;
            for (size_t i = 0; i < sizes[slot]; i++) {
                if (((uint8_t *)live[slot])[i] != tag) {
                    check(0 && "block contents were overwritten by another block", __LINE__);
                    return;
                }
            }
            mm_free(live[slot]);
            live[slot] = NULL;
        } else {
            const size_t want = 1u + (seed >> 8) % 200u;
            uint8_t *p = mm_malloc(want);
            if (p != NULL) {
                check_eq((uintmax_t)((uintptr_t)p % 8u), 0u, __LINE__);
                check(p >= heap && p + want <= heap + len, __LINE__);
                memset(p, (int)slot, want);
                live[slot] = p;
                sizes[slot] = want;
            }
        }
    }
    for (size_t s = 0; s < 32; s++) {
        mm_free(live[s]);
    }
}

static void test_case2_merge_with_next(void) {
    if (!check(mm_init(s_heap, 1024), __LINE__)) return;
    uint8_t *a = mm_malloc(100);
    uint8_t *b = mm_malloc(100);
    if (!check(a && b, __LINE__)) return;
    mm_free(b);           /* b merges with the big free tail */
    mm_free(a);           /* a merges with (b + tail) */
    check_eq((uintmax_t)mm_largest_free(), (uintmax_t)(1024 - 24), __LINE__);
}

static void test_case3_and_case4(void) {
    if (!check(mm_init(s_heap, 1024), __LINE__)) return;
    uint8_t *a = mm_malloc(100);
    uint8_t *b = mm_malloc(100);
    uint8_t *c = mm_malloc(100);
    uint8_t *guard = mm_malloc(8);
    if (!check(a && b && c && guard, __LINE__)) return;
    mm_free(a);
    mm_free(c);
    mm_free(b);           /* case 4: a + b + c become one block */
    uint8_t *big = mm_malloc(320);
    check_ptr(big, a, __LINE__); /* fits only if all three merged */
}

static void test_fragmentation_needs_coalescing(void) {
    if (!check(mm_init(s_heap, 1024), __LINE__)) return;
    uint8_t *p[8];
    for (int i = 0; i < 8; i++) {
        p[i] = mm_malloc(100);
        if (!check(p[i] != NULL, __LINE__)) return;
    }
    for (int i = 0; i < 8; i++) {
        mm_free(p[i]);
    }
    check(mm_malloc(900) != NULL, __LINE__); /* impossible with eight separate 112-byte holes */
}

static void test_random_stress_then_one_block(void) {
    stress(s_heap, sizeof s_heap, 7u);
    /* everything merged back */
    check_eq((uintmax_t)mm_largest_free(), (uintmax_t)(sizeof s_heap - 24), __LINE__);
}

int main(void) {
    run("case2 merge with next", test_case2_merge_with_next);
    run("case3 and case4", test_case3_and_case4);
    run("fragmentation needs coalescing", test_fragmentation_needs_coalescing);
    run("random stress then one block", test_random_stress_then_one_block);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. prev_alloc = alloc_of(bp - DSIZE) reads the previous footer. next_alloc =
 *    alloc_of(hdrp(next_bp(bp))).
 *
 * 2. The prologue and epilogue are allocated, so the edges of the heap never need special cases.
 *
 * 3. Compute the total size first, move bp to the previous block if merging backwards, then write
 *    a single header/footer pair with set_block(bp, size, false). Stale tags left inside the
 *    merged block are harmless.
 *
 * FOLLOW-UP QUESTIONS
 *   - Deferred coalescing (merge only when an allocation fails): when is it better?
 *   - Internal vs external fragmentation: which does splitting cause, and which does coalescing
 *     fix?
 *   - Allocated blocks don't strictly need footers. How would you drop them? (Keep a "previous
 *     block allocated" bit in the next header.)
 */
