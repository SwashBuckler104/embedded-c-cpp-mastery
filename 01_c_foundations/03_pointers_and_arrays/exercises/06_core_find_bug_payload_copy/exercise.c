/*
 * Exercise 06 - core (15 min) - Find the bug: the payload copy that only works sometimes
 *
 * A CAN message struct used to hold its payload inside the struct
 * (uint8_t payload[8]). A refactor changed it to a pointer into the receive
 * buffer, to save a copy. Since then the logger sometimes records garbage,
 * and short frames crash. Full 8-byte frames still look fine.
 *
 * TASK
 *   copy_payload() below has a bug. Find it and fix it.
 *   It should copy min(m->len, dst_size) bytes into dst and return that count.
 *   Don't change the function signature.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   With the bug, the first check passes and then AddressSanitizer stops the
 *   program with "stack-buffer-overflow" (or "global-buffer-overflow") and
 *   points at the memcpy line. Read that report: it tells you how many bytes
 *   were read and from where.
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    uint32_t id;
    uint8_t len;            /* number of valid payload bytes, 0..8 */
    const uint8_t *payload; /* used to be: uint8_t payload[8]; */
} can_msg_t;

/* ===================== YOUR CODE ===================== */

size_t copy_payload(const can_msg_t *m, uint8_t *dst, size_t dst_size) {
    size_t n = sizeof(m->payload); /* worked when payload was uint8_t[8] */
    if (n > dst_size) {
        n = dst_size;
    }
    memcpy(dst, m->payload, n);
    return n;
}

/* ============ CHECKS (no need to edit below) ============ */

static int failures = 0;

static void check_value(long got, long want, const char *what) {
    const int ok = got == want;
    printf("%s  %-36s got %4ld, expected %4ld\n", ok ? "PASS" : "FAIL", what, got, want);
    if (!ok) {
        failures++;
    }
}

static void check_byte(uint8_t got, uint8_t want, const char *what) {
    const int ok = got == want;
    printf("%s  %-36s got 0x%02X, expected 0x%02X\n", ok ? "PASS" : "FAIL", what,
           (unsigned)got, (unsigned)want);
    if (!ok) {
        failures++;
    }
}

int main(void) {
    const uint8_t full[8] = {1, 2, 3, 4, 5, 6, 7, 8};
    const can_msg_t m_full = {0x123, 8, full};
    uint8_t dst[8] = {0};
    check_value((long)copy_payload(&m_full, dst, sizeof dst), 8, "8-byte frame: bytes copied");

    const uint8_t shrt[3] = {0xAA, 0xBB, 0xCC};
    const can_msg_t m_short = {0x7E8, 3, shrt};
    memset(dst, 0xEE, sizeof dst);
    check_value((long)copy_payload(&m_short, dst, sizeof dst), 3, "3-byte frame: bytes copied");
    check_byte(dst[2], 0xCC, "3-byte frame: last byte");
    check_byte(dst[3], 0xEE, "3-byte frame: nothing written after");

    const uint8_t six[6] = {9, 8, 7, 6, 5, 4};
    const can_msg_t m_six = {0x1, 6, six};
    uint8_t small[4];
    check_value((long)copy_payload(&m_six, small, sizeof small), 4,
                "destination too small: clamped");

    const can_msg_t m_empty = {0x100, 0, NULL};
    dst[0] = 0x55;
    check_value((long)copy_payload(&m_empty, dst, sizeof dst), 0, "empty frame: bytes copied");
    check_byte(dst[0], 0x55, "empty frame: dst untouched");

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. What is sizeof of a pointer on this machine? Why does that number hide
 *    the bug for full 8-byte frames?
 *
 * 2. sizeof is worked out at compile time from the TYPE. It can never know
 *    how many bytes a pointer points to.
 *
 * 3. The struct already carries the length: use m->len, clamped to dst_size.
 *    (And on a 32-bit MCU, where a pointer is 4 bytes, the old code would
 *    have silently copied only 4 bytes of every frame.)
 */
