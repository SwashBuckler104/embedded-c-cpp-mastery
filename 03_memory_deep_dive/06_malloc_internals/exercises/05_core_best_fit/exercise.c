/*
 * Exercise 05 - core (20 min, allocator part 3) - Placement policy: first fit vs best fit
 *
 * The allocator from part 2 uses first fit. Replace find_fit with best fit: choose the smallest
 * free block that is large enough, and stop early on an exact fit. The checks build a heap where
 * first fit splits a large hole for a small request and then can't satisfy a later large
 * request, while best fit can.
 *
 *      free list (address order):  [ 64-byte hole ] ... [ 32-byte hole ]
 *      request 24 (block 32):  first fit -> splits the 64   best fit -> takes the 32
 *      request 56 (block 64):  first fit -> FAILS           best fit -> takes the 64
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

/* TODO: change this to BEST fit: the smallest free block that is large enough. */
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

/* Merge free block bp with free neighbours; returns the merged block.
 * The previous block's footer sits just before bp's header, which is what
 * makes the backward step O(1). */
static uint8_t *coalesce(uint8_t *bp) {
    const bool prev_alloc = alloc_of(bp - DSIZE);
    const bool next_alloc = alloc_of(hdrp(next_bp(bp)));
    size_t size = size_of(hdrp(bp));

    if (prev_alloc && next_alloc) {            /* case 1: nothing to merge */
        return bp;
    }
    if (prev_alloc && !next_alloc) {           /* case 2: merge with next */
        size += size_of(hdrp(next_bp(bp)));
    } else if (!prev_alloc && next_alloc) {    /* case 3: merge with previous */
        size += size_of(hdrp(prev_bp(bp)));
        bp = prev_bp(bp);
    } else {                                   /* case 4: merge all three */
        size += size_of(hdrp(prev_bp(bp))) + size_of(hdrp(next_bp(bp)));
        bp = prev_bp(bp);
    }
    set_block(bp, size, false);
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

static void test_best_fit_preserves_the_large_hole(void) {
    if (!check(mm_init(s_heap, 1024), __LINE__)) return;
    uint8_t *big_hole = mm_malloc(56);   /* 64-byte block */
    uint8_t *guard1 = mm_malloc(8);
    uint8_t *small_hole = mm_malloc(24); /* 32-byte block */
    uint8_t *guard2 = mm_malloc(8);
    if (!check(big_hole && guard1 && small_hole && guard2, __LINE__)) return;
    uint8_t *rest = mm_malloc(mm_largest_free()); /* fill everything else */
    if (!check(rest != NULL, __LINE__)) return;
    mm_free(big_hole);
    mm_free(small_hole);
    /* First fit would split the 64-byte hole for this 24-byte request ... */
    check_ptr(mm_malloc(24), small_hole, __LINE__);
    /* ... and then this one would fail. Best fit keeps the 64-byte hole. */
    check_ptr(mm_malloc(56), big_hole, __LINE__);
}

static void test_exact_fit_preferred(void) {
    if (!check(mm_init(s_heap, 1024), __LINE__)) return;
    uint8_t *a = mm_malloc(100);
    uint8_t *g = mm_malloc(8);
    uint8_t *b = mm_malloc(40);
    uint8_t *g2 = mm_malloc(8);
    if (!check(a && g && b && g2, __LINE__)) return;
    mm_free(a);
    mm_free(b);
    check_ptr(mm_malloc(40), b, __LINE__);
}

static void test_random_stress(void) { stress(s_heap, sizeof s_heap, 3u); }

int main(void) {
    run("best fit preserves the large hole", test_best_fit_preserves_the_large_hole);
    run("exact fit preferred", test_exact_fit_preferred);
    run("random stress", test_random_stress);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Track best and best_size while walking all blocks.
 *
 * 2. An exact match can't be beaten, so break out immediately.
 *
 * 3. Best fit's cost is a full scan on every allocation. Segregated free lists (one list per size
 *    class) give near-best-fit placement in close to O(1). That's how dlmalloc, TLSF and FreeRTOS
 *    heap_4's size-ordered variants are designed.
 *
 * FOLLOW-UP QUESTIONS
 *   - Name a workload where best fit fragments worse than first fit (it tends to leave tiny,
 *     unusable slivers).
 *   - What does TLSF (Two-Level Segregated Fit) guarantee, and why do real-time systems like it?
 *     (O(1) malloc and free with bounded fragmentation, using two bitmaps and CLZ.)
 */
