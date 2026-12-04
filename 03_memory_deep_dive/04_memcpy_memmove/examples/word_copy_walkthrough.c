/*
 * word_copy_walkthrough.c - how a fast memcpy splits a copy into prologue, words and tail
 *
 * When src and dst share the same misalignment, an optimised memcpy copies
 * single bytes until dst is word-aligned (src then is too), then whole words,
 * then the last few bytes:
 *
 *   dst: ...|x x x [ b b b b b b b b ][ b b b b b b b b ] b b|...
 *                  ^ word boundary
 *   prologue: bytes until dst is word-aligned
 *   body:     whole words, one load + one store each
 *   tail:     the remaining bytes (fewer than one word)
 *
 * If src and dst have DIFFERENT misalignments, aligning one leaves the other
 * misaligned. Real implementations then load aligned words and merge them
 * with shifts, or (simplest, and fine on CPUs with fast unaligned loads) use
 * memcpy into a local for each word.
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g word_copy_walkthrough.c -o word_copy_walkthrough && ./word_copy_walkthrough
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

typedef struct {
    size_t prologue, words, tail;
} split_t;

/* How a copy of n bytes to address dst splits, for a word of `word` bytes. */
static split_t plan(uintptr_t dst, size_t n, size_t word) {
    split_t s = {0, 0, 0};
    /* bytes from dst up to the next multiple of word (0 if already aligned) */
    size_t head = (word - (dst & (word - 1u))) & (word - 1u);
    if (head > n) {
        head = n;
    }
    s.prologue = head;
    s.words = (n - head) / word;
    s.tail = n - head - s.words * word;
    return s;
}

static void show(uintptr_t dst, size_t n, const char *note) {
    const split_t s = plan(dst, n, 8);
    printf("dst 0x%04X, %3zu bytes: prologue %zu, words %2zu, tail %zu  (%s)\n", (unsigned)dst,
           n, s.prologue, s.words, s.tail, note);
}

int main(void) {
    printf("--- 1. Splitting a copy with 8-byte words ---\n");
    show(0x1003u, 100, "5 bytes reach 0x1008; 95 = 11 x 8 + 7");
    show(0x1000u, 64, "already aligned: words only");
    show(0x1001u, 3, "tiny copy: never reaches a boundary");
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. Splitting a copy with 8-byte words ---
 *   dst 0x1003, 100 bytes: prologue 5, words 11, tail 7  (5 bytes reach 0x1008; 95 = 11 x 8 + 7)
 *   dst 0x1000,  64 bytes: prologue 0, words  8, tail 0  (already aligned: words only)
 *   dst 0x1001,   3 bytes: prologue 3, words  0, tail 0  (tiny copy: never reaches a boundary)
 */
