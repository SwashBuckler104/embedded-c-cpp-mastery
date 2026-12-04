/*
 * Exercise 03 - core (40-60 min, allocator part 1) - An implicit-free-list allocator (first fit)
 *
 * Write the core of a malloc that manages a fixed byte array, the way an embedded C library or
 * a custom allocator does. Blocks carry a 4-byte header and footer (size | alloc bit), and
 * payloads are 8-byte aligned. The helpers for reading and writing tags and moving between
 * blocks are given in exercise.c. You write the policy.
 *
 *      | pad | prologue hdr | prologue ftr | hdr | payload ... | ftr | hdr | ... | epilogue hdr |
 *                                            ^ bp (8-aligned) = what mm_malloc returns
 *
 *     bool mm_init(void *mem, size_t len);   // given
 *     void *mm_malloc(size_t size);          // TODO: first fit + split
 *     void mm_free(void *p);                 // TODO: mark free (no coalescing in this part)
 *     size_t mm_largest_free(void);          // given
 *
 * RULES
 *   - Block size = adjust(size): payload + 8 bytes of tags, rounded up to 8, minimum 16.
 *   - First fit: scan from the first block and take the first free block with size >= asize.
 *   - Split: if the remainder is at least 16 bytes, cut it off as a new free block.
 *   - mm_malloc(0) returns NULL, and so does a request that can't be satisfied.
 *
 *   Expected complexity: mm_malloc O(number of blocks), mm_free O(1).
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

/* TODO: implement find_fit (first fit), place (with splitting) and mm_malloc.
 * The helpers above do all the bit work. Start with adjust(size). */
void *mm_malloc(size_t size) {
    (void)size;
    (void)next_bp;
    (void)prev_bp;
    (void)adjust;
    return NULL;
}

/* TODO: mark the block free (header and footer). No coalescing yet. */
void mm_free(void *p) { (void)p; }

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

static void test_init_validation(void) {
    check(!mm_init(s_heap + 4, 1024), __LINE__); /* misaligned */
    check(!mm_init(s_heap, 1020), __LINE__);     /* not a multiple of 8 */
    check(!mm_init(s_heap, 16), __LINE__);       /* too small */
    check(mm_init(s_heap, 1024), __LINE__);
    /* pad + prologue + epilogue + hdr/ftr */
    check_eq((uintmax_t)mm_largest_free(), (uintmax_t)(1024 - 24), __LINE__);
}

static void test_alignment_and_no_overlap(void) {
    if (!check(mm_init(s_heap, sizeof s_heap), __LINE__)) return;
    uint8_t *a = mm_malloc(1);
    uint8_t *b = mm_malloc(13);
    uint8_t *c = mm_malloc(100);
    if (!check(a != NULL && b != NULL && c != NULL, __LINE__)) return;
    check_eq((uintmax_t)((uintptr_t)a % 8u), 0u, __LINE__);
    check_eq((uintmax_t)((uintptr_t)b % 8u), 0u, __LINE__);
    check_eq((uintmax_t)((uintptr_t)c % 8u), 0u, __LINE__);
    check(a + 1 <= b && b + 13 <= c, __LINE__); /* first fit from the start: increasing addresses */
    /* 1-byte request -> minimum 16-byte block */
    check_eq((uintmax_t)(b - a), 16, __LINE__);
}

static void test_free_then_reuse_first_fit(void) {
    if (!check(mm_init(s_heap, sizeof s_heap), __LINE__)) return;
    uint8_t *a = mm_malloc(40);
    uint8_t *b = mm_malloc(40);
    if (!check(a != NULL && b != NULL, __LINE__)) return;
    mm_free(a);
    check_ptr(mm_malloc(40), a, __LINE__);
    check(mm_malloc(0) == NULL, __LINE__);
    mm_free(NULL);
}

static void test_exhaustion(void) {
    if (!check(mm_init(s_heap, 1024), __LINE__)) return;
    uint8_t *all = mm_malloc(1000);
    if (!check(all != NULL, __LINE__)) return;
    memset(all, 0xAB, 1000);
    check(mm_malloc(1) == NULL, __LINE__);
    check(mm_malloc(SIZE_MAX) == NULL, __LINE__);
}

static void test_random_stress(void) { stress(s_heap, sizeof s_heap, 1u); }

int main(void) {
    run("init validation", test_init_validation);
    run("alignment and no overlap", test_alignment_and_no_overlap);
    run("free then reuse first fit", test_free_then_reuse_first_fit);
    run("exhaustion", test_exhaustion);
    run("random stress", test_random_stress);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. find_fit walks for (bp = s_first_bp; size_of(hdrp(bp)) > 0; bp = next_bp(bp)). The epilogue's
 *    size 0 stops the walk.
 *
 * 2. place(bp, asize): if csize - asize >= MIN_BLOCK, write the allocated block with set_block(bp,
 *    asize, true) and the remainder with set_block(next_bp(bp), csize - asize, false).
 *
 * 3. mm_free: set_block(bp, size_of(hdrp(bp)), false). Without coalescing, the heap fragments
 *    quickly. That's part 2.
 */
