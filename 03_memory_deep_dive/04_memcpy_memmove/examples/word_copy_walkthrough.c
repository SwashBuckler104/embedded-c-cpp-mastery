/*
 * word_copy_walkthrough.c - how an optimised memcpy splits a copy when src
 * and dst share the same misalignment:
 *
 *   dst: ...|x x x [ b b b b b b b b ][ b b b b b b b b ] b b|...
 *                  ^ word boundary
 *   prologue: bytes until dst is word-aligned (src then is too)
 *   body:     whole words, one load + one store each
 *   tail:     the remaining < word-size bytes
 *
 * If src and dst have DIFFERENT misalignments, aligning one leaves the other
 * misaligned; real implementations then load aligned words and merge them with
 * shifts, or (simplest, and fine on CPUs with fast unaligned loads) use memcpy
 * into a local for each word.
 */
#include <stddef.h>
#include <stdint.h>

#include "emb_test.h"

typedef struct {
    size_t prologue, words, tail;
} split_t;

static split_t plan(uintptr_t dst, size_t n, size_t word) {
    split_t s = {0, 0, 0};
    size_t head = (word - (dst & (word - 1u))) & (word - 1u);
    if (head > n) {
        head = n;
    }
    s.prologue = head;
    s.words = (n - head) / word;
    s.tail = n - head - s.words * word;
    return s;
}

TEST(splits) {
    const split_t a = plan(0x1003u, 100, 8); /* 5 bytes to reach 0x1008 */
    CHECK_EQ(a.prologue, 5);
    CHECK_EQ(a.words, 11);
    CHECK_EQ(a.tail, 7);
    const split_t b = plan(0x1000u, 64, 8);  /* already aligned: words only */
    CHECK_EQ(b.prologue, 0);
    CHECK_EQ(b.words, 8);
    CHECK_EQ(b.tail, 0);
    const split_t c = plan(0x1001u, 3, 8);   /* tiny copy: never reaches a boundary */
    CHECK_EQ(c.prologue, 3);
    CHECK_EQ(c.words, 0);
}
