/*
 * Exercise 08 - interview (10 min) - Quiz: integrity checks, framing and CAN
 *
 * True or false?
 *
 *   #   Statement
 *   1   A CRC-16 detects every single-bit error in a message.
 *   2   A CRC-16 detects every burst error of 16 bits or fewer.
 *   3   An 8-bit sum checksum detects two bytes being swapped.
 *   4   Two CRC-16 implementations with the same polynomial always produce the same value.
 *   5   A CRC protects against deliberate tampering as well as against noise.
 *   6   COBS-encoded data never contains a 0x00 byte.
 *   7   SLIP's worst-case overhead is one extra byte per 254 bytes of payload.
 *   8   On a CAN bus, the frame with the numerically lowest identifier wins arbitration.
 *   9   Two CAN nodes may safely transmit data frames with the same identifier.
 *   10  Classic CAN carries at most 8 data bytes per frame, CAN FD up to 64.
 *   11  A CAN node that accumulates too many transmit errors eventually goes bus-off and stops
 *       transmitting.
 *   12  Modbus RTU sends register values big-endian but its CRC low byte first.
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
    "?", /*  1: A CRC-16 detects every single-bit error in a message. */
    "?", /*  2: A CRC-16 detects every burst error of 16 bits or fewer. */
    "?", /*  3: An 8-bit sum checksum detects two bytes being swapped. */
    "?", /*  4: Two CRC-16 implementations with the same polynomial always produce the same
            value. */
    "?", /*  5: A CRC protects against deliberate tampering as well as against noise. */
    "?", /*  6: COBS-encoded data never contains a 0x00 byte. */
    "?", /*  7: SLIP's worst-case overhead is one extra byte per 254 bytes of payload. */
    "?", /*  8: On a CAN bus, the frame with the numerically lowest identifier wins
            arbitration. */
    "?", /*  9: Two CAN nodes may safely transmit data frames with the same identifier. */
    "?", /* 10: Classic CAN carries at most 8 data bytes per frame, CAN FD up to 64. */
    "?", /* 11: A CAN node that accumulates too many transmit errors eventually goes bus-off
            and stops transmitting. */
    "?", /* 12: Modbus RTU sends register values big-endian but its CRC low byte first. */
};

/* ============ CHECKS (no need to edit below) ============ */

static const uint32_t answer_hashes[] = {
    0x4DB211E5u,
    0x4DB211E5u,
    0x0B069958u,
    0x0B069958u,
    0x0B069958u,
    0x4DB211E5u,
    0x0B069958u,
    0x4DB211E5u,
    0x0B069958u,
    0x4DB211E5u,
    0x4DB211E5u,
    0x4DB211E5u,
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

static void test_integrity_quiz(void) { check_answers(); }

int main(void) {
    test_integrity_quiz();

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. A CRC is defined by its width, polynomial, initial value, reflection and final XOR, not the
 *    polynomial alone. It's a linear function, so anyone who can change the data can fix up the
 *    CRC. Authentication needs a MAC or a signature.
 *
 * 2. SLIP escapes each special byte into two, so a payload made of them doubles. COBS is the one
 *    with a fixed bound.
 */
