/*
 * Exercise 06 - core (30 min, allocator part 4) - A heap consistency checker
 *
 * Allocator bugs corrupt memory far from where they happen. Every serious allocator has a
 * checker that walks the heap and validates every invariant. You run it after each operation in
 * debug builds, or from a test. Implement mm_check for the coalescing allocator.
 *
 *     bool mm_check(void);   // true iff the heap is consistent
 *
 * INVARIANTS TO VERIFY
 *   1. The prologue header and footer are intact (size 8 | alloc).
 *   2. Every block's header equals its footer.
 *   3. Block sizes are multiples of 8 and at least 16. Tag bits 1-2 are zero.
 *   4. Every payload is 8-byte aligned.
 *   5. No two consecutive blocks are both free (coalescing never missed one).
 *   6. The walk ends at the epilogue (size 0 | alloc), which sits exactly in the last word of the
 *      region. No block may extend past it.
 *
 *   Layout reminder: for a payload pointer bp, the header is at bp - 4 and the footer at bp +
 *   size - 8.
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
bool mm_check(void);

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

/* TODO: walk the heap and verify every invariant (see the comment at the top).
 * Return false at the first violation. */
bool mm_check(void) { return true; }

/* ============ CHECKS (no need to edit below) ============ */

static int failures = 0;

static int check(int ok, int line) {
    if (!ok) {
        printf("      line %d: check failed\n", line);
        failures++;
    }
    return ok;
}

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

static _Alignas(8) uint8_t s_heap[2048];

static uint32_t rd(const uint8_t *p) {
    uint32_t v;
    memcpy(&v, p, 4);
    return v;
}
static void wr(uint8_t *p, uint32_t v) { memcpy(p, &v, 4); }

static uint8_t *a, *b, *c;

static void setup(void) {
    if (!check(mm_init(s_heap, sizeof s_heap), __LINE__)) return;
    a = mm_malloc(40);   /* 48-byte block */
    b = mm_malloc(40);
    c = mm_malloc(40);
    if (!check(a && b && c, __LINE__)) return;
}

static void test_healthy_heaps_pass(void) {
    setup();
    check(mm_check(), __LINE__);
    mm_free(b);
    check(mm_check(), __LINE__);
    mm_free(a);
    mm_free(c);
    check(mm_check(), __LINE__);
}

static void test_footer_mismatch_detected(void) {
    setup();
    wr(b + 48 - 8, rd(b - 4) ^ 0x10u); /* corrupt b's footer */
    check(!mm_check(), __LINE__);
}

static void test_stray_flag_bits_detected(void) {
    setup();
    wr(b - 4, rd(b - 4) | 0x2u);
    wr(b + 48 - 8, rd(b + 48 - 8) | 0x2u); /* consistent, but bit 1 must be 0 */
    check(!mm_check(), __LINE__);
}

static void test_adjacent_free_blocks_detected(void) {
    setup();
    mm_free(a);                                 /* a is free (b allocated next to it) */
    wr(b - 4, rd(b - 4) & ~1u);                 /* mark b free without coalescing */
    wr(b + 48 - 8, rd(b + 48 - 8) & ~1u);
    check(!mm_check(), __LINE__);
}

static void test_block_running_off_the_heap_detected(void) {
    setup();
    const uint32_t huge = (uint32_t)(sizeof s_heap) | 1u;
    wr(c - 4, huge); /* c claims to extend past the end */
    check(!mm_check(), __LINE__);
}

static void test_clobbered_prologue_detected(void) {
    setup();
    wr(s_heap + 4, 0u);
    check(!mm_check(), __LINE__);
}

int main(void) {
    run("healthy heaps pass", test_healthy_heaps_pass);
    run("footer mismatch detected", test_footer_mismatch_detected);
    run("stray flag bits detected", test_stray_flag_bits_detected);
    run("adjacent free blocks detected", test_adjacent_free_blocks_detected);
    run("block running off the heap detected", test_block_running_off_the_heap_detected);
    run("clobbered prologue detected", test_clobbered_prologue_detected);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Walk with the same loop as find_fit, but check bounds before trusting a size. A corrupted
 *    size can send next_bp anywhere.
 *
 * 2. Remember whether the previous block was free.
 *
 * 3. Validate sz <= s_heap_hi - WSIZE - h before reading the footer, so you never read outside the
 *    heap.
 *
 * FOLLOW-UP QUESTIONS
 *   - What can't this checker detect? (A write into an allocated payload that stays within
 *     bounds, or a double free that happens to leave the tags consistent.)
 *   - How do real allocators detect double free and buffer overruns? (Canaries/red zones around
 *     payloads, magic numbers in free blocks, glibc's malloc_check.)
 */
