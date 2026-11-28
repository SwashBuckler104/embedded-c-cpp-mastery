#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "api.h"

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

void *mm_realloc(void *p, size_t size) {
    if (p == NULL) {
        return mm_malloc(size);
    }
    if (size == 0u) {
        mm_free(p);
        return NULL;
    }
    uint8_t *bp = p;
    const size_t asize = adjust(size);
    if (asize == 0u) {
        return NULL;
    }
    const size_t csize = size_of(hdrp(bp));
    if (asize <= csize) { /* shrink (or same) in place; give back a usable tail */
        if (csize - asize >= MIN_BLOCK) {
            set_block(bp, asize, true);
            uint8_t *tail = next_bp(bp);
            set_block(tail, csize - asize, false);
            (void)coalesce(tail);
        }
        return bp;
    }
    uint8_t *nb = next_bp(bp);
    if (!alloc_of(hdrp(nb)) && csize + size_of(hdrp(nb)) >= asize) { /* grow into next */
        const size_t total = csize + size_of(hdrp(nb));
        if (total - asize >= MIN_BLOCK) {
            set_block(bp, asize, true);
            set_block(next_bp(bp), total - asize, false);
        } else {
            set_block(bp, total, true);
        }
        return bp;
    }
    void *np = mm_malloc(size); /* move: the old block stays valid if this fails */
    if (np == NULL) {
        return NULL;
    }
    memcpy(np, p, csize - DSIZE);
    mm_free(p);
    return np;
}
