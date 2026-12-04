/*
 * Solution 05 - Find the bug: the receive buffer that lived on the stack
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* ===================== SOLUTION ===================== */

/* ---- driver: keeps the caller's buffer until the transfer completes ---- */
static uint8_t *s_rx_buf;
static size_t s_rx_len;
static volatile bool s_rx_done;

static void uart_start_rx(uint8_t *buf, size_t len) {
    s_rx_buf = buf;
    s_rx_len = len;
    s_rx_done = false;
}

void uart_rx_complete_isr(const uint8_t *incoming, size_t n) {
    if (s_rx_buf != NULL) {
        memcpy(s_rx_buf, incoming, n < s_rx_len ? n : s_rx_len);
        s_rx_done = true;
    }
}

/* ---- application ---- */
/* The buffer must stay valid until the ISR has filled it, long after
 * app_request_reading() returns, so it has static storage duration. */
static uint8_t s_rx_frame[4];

bool app_request_reading(void) {
    uart_start_rx(s_rx_frame, sizeof s_rx_frame);
    return true;
}

bool app_poll_reading(uint16_t *out) {
    if (!s_rx_done) {
        return false;
    }
    /* frame: 0xAA, value_hi, value_lo, checksum(xor) */
    const uint8_t *f = s_rx_frame;
    if (f[0] != 0xAAu || (uint8_t)(f[1] ^ f[2]) != f[3]) {
        return false;
    }
    *out = (uint16_t)((f[1] << 8) | f[2]);
    return true;
}

/* ============ CHECKS (same as exercise.c) ============ */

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

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

/* Something unrelated that uses the stack between request and completion. */
static unsigned unrelated_work(unsigned n) {
    volatile uint8_t scratch[64];
    for (unsigned i = 0; i < sizeof scratch; i++) {
        scratch[i] = (uint8_t)(n + i);
    }
    return scratch[n % 64u];
}

static void test_reading_survives_until_completion(void) {
    check(app_request_reading(), __LINE__);
    (void)unrelated_work(7);
    const uint8_t frame[4] = {0xAA, 0x12, 0x34, 0x12 ^ 0x34};
    uart_rx_complete_isr(frame, sizeof frame);
    (void)unrelated_work(9);
    uint16_t v = 0;
    check(app_poll_reading(&v), __LINE__);
    check_eq((uintmax_t)v, 0x1234, __LINE__);
}

static void test_not_ready_until_isr(void) {
    check(app_request_reading(), __LINE__);
    uint16_t v = 0;
    check(!app_poll_reading(&v), __LINE__);
    const uint8_t frame[4] = {0xAA, 0x00, 0x2A, 0x2A};
    uart_rx_complete_isr(frame, sizeof frame);
    check(app_poll_reading(&v), __LINE__);
    check_eq((uintmax_t)v, 42, __LINE__);
}

int main(void) {
    run("reading survives until completion", test_reading_survives_until_completion);
    run("not ready until isr", test_not_ready_until_isr);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
