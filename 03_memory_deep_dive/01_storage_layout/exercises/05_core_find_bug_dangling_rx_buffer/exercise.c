/*
 * Exercise 05 - core (15 min) - Find the bug: the receive buffer that lived on the stack
 *
 * An asynchronous UART driver remembers the caller's buffer and fills it later, from the
 * receive-complete interrupt. The application asks for a 4-byte sensor reading and parses it
 * when the transfer is done. On the bench the value is usually right. In the field it's
 * occasionally garbage, and the device sometimes crashes after an unrelated function call.
 * Under asan-ubsan, ASan reports stack-use-after-return.
 *
 * exercise.c contains the driver and the application. Fix the application without changing the
 * driver's contract ("the buffer must stay valid until completion") or the API above:
 *
 *     bool app_request_reading(void);                               // start a 4-byte read
 *     void uart_rx_complete_isr(const uint8_t *incoming, size_t n); // "hardware" completion
 *     bool app_poll_reading(uint16_t *out);                         // true once data arrived
 *
 * WHY ASAN NEEDS AN OPTION FOR THIS
 *   Detecting use-after-return requires ASan to move frames onto a "fake stack" that isn't reused
 *   immediately. It's the default since Clang 15 and opt-in with GCC and older Clang. This repo's
 *   test binaries opt in through __asan_default_options() in the harness, and CTest also sets
 *   ASAN_OPTIONS=detect_stack_use_after_return=1.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* ===================== YOUR CODE ===================== */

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
static uint8_t *s_pending;

bool app_request_reading(void) {
    uint8_t buf[4];
    uart_start_rx(buf, sizeof buf);
    s_pending = buf;
    return true;
}

bool app_poll_reading(uint16_t *out) {
    if (!s_rx_done) {
        return false;
    }
    /* frame: 0xAA, value_hi, value_lo, checksum(xor) */
    const uint8_t *f = s_pending;
    if (f[0] != 0xAAu || (uint8_t)(f[1] ^ f[2]) != f[3]) {
        return false;
    }
    *out = (uint16_t)((f[1] << 8) | f[2]);
    return true;
}

/* ============ CHECKS (no need to edit below) ============ */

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

/*
 * HINTS (read one at a time)
 *
 * 1. Where does buf in app_request_reading live, and what happens to that memory when the function
 *    returns?
 *
 * 2. The ISR writes into a stack frame that now belongs to whatever function runs next. That's the
 *    "crash after an unrelated call".
 *
 * 3. The buffer must outlive the transfer: give it static storage duration, a file-scope static
 *    uint8_t s_rx[4]; owned by the application module.
 */
