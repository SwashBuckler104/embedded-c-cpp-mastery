/*
 * Exercise 08 - interview (10 min) - Quiz: peripherals and buses
 *
 * True or false?
 *
 *   #   Statement
 *   1   With 8N1 framing, a UART at 115200 baud carries at most 11520 bytes per second.
 *   2   SPI mode 0 is CPOL = 0, CPHA = 0: the clock idles low and data is sampled on the rising
 *       edge.
 *   3   I2C lines are open-drain and need pull-up resistors.
 *   4   SPI acknowledges every byte with an ACK bit, like I2C.
 *   5   An I2C slave may hold SCL low to make the master wait (clock stretching).
 *   6   Two UART devices must share a clock line to communicate.
 *   7   A longer ADC sample time helps when measuring a high-impedance source.
 *   8   A DMA channel in circular mode stops after filling the buffer once.
 *   9   A floating (unconnected, no pull resistor) digital input reliably reads 0.
 *   10  CAN uses a differential pair, which is why it tolerates electrical noise well.
 *   11  Raising a motor's PWM frequency always improves efficiency.
 *   12  The 7-bit I2C address 0x68 appears on the wire as the byte 0xD0 for a write.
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
    "?", /*  1: With 8N1 framing, a UART at 115200 baud carries at most 11520 bytes per
            second. */
    "?", /*  2: SPI mode 0 is CPOL = 0, CPHA = 0: the clock idles low and data is sampled on
            the rising edge. */
    "?", /*  3: I2C lines are open-drain and need pull-up resistors. */
    "?", /*  4: SPI acknowledges every byte with an ACK bit, like I2C. */
    "?", /*  5: An I2C slave may hold SCL low to make the master wait (clock stretching). */
    "?", /*  6: Two UART devices must share a clock line to communicate. */
    "?", /*  7: A longer ADC sample time helps when measuring a high-impedance source. */
    "?", /*  8: A DMA channel in circular mode stops after filling the buffer once. */
    "?", /*  9: A floating (unconnected, no pull resistor) digital input reliably reads 0. */
    "?", /* 10: CAN uses a differential pair, which is why it tolerates electrical noise
            well. */
    "?", /* 11: Raising a motor's PWM frequency always improves efficiency. */
    "?", /* 12: The 7-bit I2C address 0x68 appears on the wire as the byte 0xD0 for a write. */
};

/* ============ CHECKS (no need to edit below) ============ */

static const uint32_t answer_hashes[] = {
    0x4DB211E5u,
    0x4DB211E5u,
    0x4DB211E5u,
    0x0B069958u,
    0x4DB211E5u,
    0x0B069958u,
    0x4DB211E5u,
    0x0B069958u,
    0x0B069958u,
    0x4DB211E5u,
    0x0B069958u,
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

static void test_peripheral_quiz(void) { check_answers(); }

int main(void) {
    test_peripheral_quiz();

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. 8N1 = 1 start bit, 8 data bits, no parity, 1 stop bit.
 *
 * 2. UART is asynchronous: both ends agree on a bit rate in advance, and the receiver
 *    resynchronises on each start bit. SPI is synchronous but has no acknowledgement at all.
 *
 * 3. Each PWM switching event costs energy in the transistors, so switching losses grow with
 *    frequency. The address byte is addr << 1 | R/W.
 */
