/*
 * Solution 06 - Find the bug: the payload copy that only works sometimes
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 *
 * THE BUG
 *   sizeof(m->payload) is the size of a POINTER (8 on a PC, 4 on a Cortex-M),
 *   not the number of bytes it points to. On a PC that happens to equal a
 *   full CAN frame, so 8-byte frames worked by luck and short frames read
 *   past the end of their buffer.
 *
 * THE FIX
 *   The length lives in the message (m->len), not in the type of the pointer.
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

size_t copy_payload(const can_msg_t *m, uint8_t *dst, size_t dst_size) {
    size_t n = m->len;
    if (n > dst_size) {
        n = dst_size;
    }
    if (n != 0) {
        memcpy(dst, m->payload, n); /* payload may be NULL when len is 0 */
    }
    return n;
}

/* ============ CHECKS (same as exercise.c) ============ */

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
