/*
 * Exercise 01 - warm-up (10 min) - Quiz: the right access for each register type
 *
 * Datasheets label each register field with an access type. For each task, pick the correct C
 * statement. FLAG, PIN5 and MODE_Msk are single-bit or field masks, and r points to the
 * register block.
 *
 *   #  Register / task
 *   1  SR is rc_w1 (write 1 to clear). Acknowledge only FLAG.
 *   2  SR is rc_w0 (write 0 to clear, writing 1 has no effect). Acknowledge only FLAG.
 *   3  BSRR is write-only: bits 0-15 set pins, bits 16-31 reset pins. Drive pin 5 high.
 *   4  Same BSRR: drive pin 5 low.
 *   5  ODR is rw, but an ISR also writes other pins of it. Toggle pin 5 safely without masking
 *      interrupts (no BSRR, Cortex-M3 with bit-banding).
 *   6  DR is rc_r (reading pops the RX FIFO). Get one received byte for two uses.
 *   7  CR is rw. Change the 3-bit MODE field to 2.
 *   8  CR is write-only (reads return 0). Set ENABLE without losing the other configured bits.
 *
 * Statements:
 *
 * - a: r->CR = (r->CR & ~MODE_Msk) | (2u << MODE_Pos);
 * - b: r->BSRR = PIN5 << 16;
 * - c: r->SR = ~FLAG;
 * - d: r->SR = FLAG;
 * - e: shadow |= ENABLE; r->CR = shadow;
 * - f: r->BSRR = PIN5;
 * - g: uint8_t b = (uint8_t)r->DR; then use b twice
 * - h: write 0 or 1 to the bit-band alias word of ODR bit 5
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   Fill in the answers[] array below, then build and run. Each answer prints
 *   PASS or FAIL. solution.c has the answers with explanations.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== YOUR ANSWERS ===================== */

static const char *const answers[] = {
    "?", /*  1: SR is rc_w1 (write 1 to clear). Acknowledge only FLAG. */
    "?", /*  2: SR is rc_w0 (write 0 to clear, writing 1 has no effect). Acknowledge only
            FLAG. */
    "?", /*  3: BSRR is write-only: bits 0-15 set pins, bits 16-31 reset pins. Drive pin 5
            high. */
    "?", /*  4: Same BSRR: drive pin 5 low. */
    "?", /*  5: ODR is rw, but an ISR also writes other pins of it. Toggle pin 5 safely
            without masking interrupts (no BSRR, Cortex-M3 with bit-banding). */
    "?", /*  6: DR is rc_r (reading pops the RX FIFO). Get one received byte for two uses. */
    "?", /*  7: CR is rw. Change the 3-bit MODE field to 2. */
    "?", /*  8: CR is write-only (reads return 0). Set ENABLE without losing the other
            configured bits. */
};

/* ============ CHECKS (no need to edit below) ============ */

static const uint32_t answer_hashes[] = {
    0xE10C2473u,
    0xE60C2C52u,
    0xE30C2799u,
    0xE70C2DE5u,
    0xED0C3757u,
    0xE20C2606u,
    0xE40C292Cu,
    0xE00C22E0u,
};

static int failures = 0;

/* Answers are compared by hash (FNV-1a of the lower-cased, trimmed text),
 * so this file does not give them away. */
static uint32_t answer_hash(const char *s) {
    uint32_t h = 2166136261u;
    int pending_space = 0;
    while (*s == ' ' || *s == '\t') {
        s++;
    }
    for (; *s != '\0'; s++) {
        if (*s == ' ' || *s == '\t') {
            pending_space = 1;
            continue;
        }
        if (pending_space) {
            h = (h ^ (uint32_t)' ') * 16777619u;
            pending_space = 0;
        }
        h = (h ^ (uint32_t)(unsigned char)tolower((unsigned char)*s)) * 16777619u;
    }
    return h;
}

static void check_answers(void) {
    const size_t n = sizeof answers / sizeof answers[0];
    for (size_t i = 0; i < n; i++) {
        const int ok = answer_hash(answers[i]) == answer_hashes[i];
        printf("%s  answer %zu: \"%s\"\n", ok ? "PASS" : "FAIL", i + 1, answers[i]);
        if (!ok) {
            failures++;
        }
    }
}

static void test_register_types_quiz(void) { check_answers(); }

int main(void) {
    test_register_types_quiz();

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. r->SR |= FLAG reads the register first. On an rc_w1 register that writes back 1 for every
 *    pending flag and clears them all.
 *
 * 2. On rc_w0, writing 1 means "leave this flag alone", so all bits except the one to clear must
 *    be 1.
 *
 * 3. A read-modify-write of a write-only register reads junk. Keep a RAM shadow of what was last
 *    written.
 */
