/*
 * Exercise 04 - core (10-15 min) - Find the bug: the UART that loses every other byte
 *
 * A receive routine copies bytes from a hardware RX FIFO into a buffer, but never more than the
 * caller's limit, using a "convenient" MIN macro:
 *
 *     #define MIN(a, b) ((a) < (b) ? (a) : (b))
 *
 *     // Read up to max bytes from the RX FIFO into dst; returns the number stored.
 *     size_t uart_read(uint8_t *dst, size_t max);
 *
 * fifo_level() reports how many bytes are waiting, and fifo_pop() removes and returns the
 * oldest one (both are simulated in the checks). Customers report that every other byte of a
 * message disappears, and that the FIFO drains twice as fast as the returned count says. Find
 * the bug in exercise.c and fix it.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* Simulated hardware, provided in the CHECKS section. */
size_t fifo_level(void);
uint8_t fifo_pop(void);
size_t uart_read(uint8_t *dst, size_t max);

/* ===================== YOUR CODE ===================== */

#define MIN(a, b) ((a) < (b) ? (a) : (b))

size_t uart_read(uint8_t *dst, size_t max) {
    size_t n = MIN(fifo_level(), max);
    for (size_t i = 0; i < n; i++) {
        dst[i] = (uint8_t)MIN(fifo_pop(), 0x7Fu); /* clip to 7-bit ASCII */
    }
    return n;
}

/* ============ CHECKS (no need to edit below) ============ */

static int failures = 0;

static int check_eq(uintmax_t got, uintmax_t want, int line) {
    if (got != want) {
        printf("      line %d: got %jd, expected %jd\n", line, (intmax_t)got, (intmax_t)want);
        failures++;
        return 0;
    }
    return 1;
}

static int check_mem(const void *got, const void *want, size_t n, int line) {
    const unsigned char *g = (const unsigned char *)got;
    const unsigned char *w = (const unsigned char *)want;
    for (size_t i = 0; i < n; i++) {
        if (g[i] != w[i]) {
            printf("      line %d: byte %zu is 0x%02X, expected 0x%02X\n", line, i, (unsigned)g[i],
                   (unsigned)w[i]);
            failures++;
            return 0;
        }
    }
    return 1;
}

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

/* --- simulated RX FIFO ---------------------------------------------------- */
static uint8_t g_fifo[64];
static size_t g_head, g_tail;

static void fifo_load(const char *s) {
    g_head = g_tail = 0;
    size_t n = strlen(s);
    memcpy(g_fifo, s, n);
    g_tail = n;
}
size_t fifo_level(void) { return g_tail - g_head; }
uint8_t fifo_pop(void) { return g_head < g_tail ? g_fifo[g_head++] : 0; }

static void test_reads_whole_message_when_it_fits(void) {
    fifo_load("HELLO");
    uint8_t buf[16] = {0};
    check_eq((uintmax_t)uart_read(buf, sizeof buf), 5, __LINE__);
    check_mem(buf, "HELLO", 5, __LINE__);
    check_eq((uintmax_t)fifo_level(), 0, __LINE__);
}

static void test_stops_at_the_limit_and_leaves_the_rest(void) {
    fifo_load("ABCDEFGH");
    uint8_t buf[4] = {0};
    check_eq((uintmax_t)uart_read(buf, sizeof buf), 4, __LINE__);
    check_mem(buf, "ABCD", 4, __LINE__);
    check_eq((uintmax_t)fifo_level(), 4, __LINE__); /* exactly 4 bytes consumed */
    check_eq((uintmax_t)uart_read(buf, sizeof buf), 4, __LINE__);
    check_mem(buf, "EFGH", 4, __LINE__);
}

static void test_clips_high_bytes(void) {
    fifo_load("A\xF0" "B");
    uint8_t buf[3];
    check_eq((uintmax_t)uart_read(buf, 3), 3, __LINE__);
    check_eq((uintmax_t)buf[0], 'A', __LINE__);
    check_eq((uintmax_t)buf[1], 0x7F, __LINE__);
    check_eq((uintmax_t)buf[2], 'B', __LINE__);
}

int main(void) {
    run("reads whole message when it fits", test_reads_whole_message_when_it_fits);
    run("stops at the limit and leaves the rest", test_stops_at_the_limit_and_leaves_the_rest);
    run("clips high bytes", test_clips_high_bytes);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Expand the macro by hand on the line that uses it.
 *
 * 2. fifo_pop() is an argument of MIN. How many times does the expansion call it when the byte is
 *    below 0x7F?
 *
 * 3. Replace the macro with a static inline function (each argument evaluated once), or read the
 *    FIFO into a local variable before comparing. Reading a hardware register has side effects:
 *    never put one in a macro argument.
 */
