/*
 * Solution 05 - Find the bug: the GNSS bytes that arrive at the radio
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef void (*uart_rx_cb_t)(void *ctx, uint8_t byte);

typedef struct {
    uint32_t base;
    uart_rx_cb_t rx_cb;
    void *rx_ctx;
    uint32_t rx_count;
} uart_t;

/* ===================== SOLUTION ===================== */

/* No file-scope state: everything that differs between instances lives in uart_t. */

void uart_init(uart_t *u, uint32_t base) {
    u->base = base;
    u->rx_cb = NULL;
    u->rx_ctx = NULL;
    u->rx_count = 0;
}

void uart_set_rx_callback(uart_t *u, uart_rx_cb_t cb, void *ctx) {
    /* On target, mask this UART's interrupt around the two writes so the ISR never sees a new
     * callback with the old context. */
    u->rx_cb = cb;
    u->rx_ctx = ctx;
}

void uart_rx_irq(uart_t *u, uint8_t byte) {
    u->rx_count++;
    if (u->rx_cb != NULL) {
        u->rx_cb(u->rx_ctx, byte);
    }
}

uint32_t uart_rx_count(const uart_t *u) { return u->rx_count; }

/* ============ CHECKS (same as exercise.c) ============ */

static int failures = 0;

static int check_eq(uintmax_t got, uintmax_t want, int line) {
    if (got != want) {
        printf("      line %d: got %jd, expected %jd\n", line, (intmax_t)got, (intmax_t)want);
        failures++;
        return 0;
    }
    return 1;
}

static int check_str(const char *got, const char *want, int line) {
    if (got == NULL || want == NULL || strcmp(got, want) != 0) {
        printf("      line %d: got \"%s\", expected \"%s\"\n", line, got ? got : "(null)",
               want ? want : "(null)");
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

typedef struct {
    char buf[32];
    size_t len;
} sink_t;

static void collect(void *ctx, uint8_t byte) {
    sink_t *s = ctx;
    if (s->len + 1u < sizeof s->buf) {
        s->buf[s->len++] = (char)byte;
        s->buf[s->len] = '\0';
    }
}

static void feed(uart_t *u, const char *text) {
    for (; *text != '\0'; text++) {
        uart_rx_irq(u, (uint8_t)*text);
    }
}

static void test_one_uart(void) {
    uart_t u;
    static sink_t s; /* static: the buggy stub keeps the pointer after the checks */
    s.len = 0;
    uart_init(&u, 0x40011000u);
    uart_set_rx_callback(&u, collect, &s);
    feed(&u, "$GP");
    check_str(s.buf, "$GP", __LINE__);
    check_eq((uintmax_t)uart_rx_count(&u), 3u, __LINE__);
}

static void test_two_uarts_keep_their_own_callbacks(void) {
    uart_t gnss_uart, radio_uart;
    static sink_t gnss, radio;
    gnss.len = radio.len = 0;
    uart_init(&gnss_uart, 0x40011000u);
    uart_init(&radio_uart, 0x40004400u);
    uart_set_rx_callback(&gnss_uart, collect, &gnss);
    uart_set_rx_callback(&radio_uart, collect, &radio);
    feed(&gnss_uart, "$GPGGA");
    feed(&radio_uart, "ACK");
    feed(&gnss_uart, ",1");
    check_str(gnss.buf, "$GPGGA,1", __LINE__);
    check_str(radio.buf, "ACK", __LINE__);
    check_eq((uintmax_t)uart_rx_count(&gnss_uart), 8u, __LINE__);
    check_eq((uintmax_t)uart_rx_count(&radio_uart), 3u, __LINE__);
}

static void test_no_callback_still_counts(void) {
    uart_t u;
    uart_init(&u, 0x40004800u);
    feed(&u, "xy");
    check_eq((uintmax_t)uart_rx_count(&u), 2u, __LINE__);
}

int main(void) {
    run("one uart", test_one_uart);
    run("two uarts keep their own callbacks", test_two_uarts_keep_their_own_callbacks);
    run("no callback still counts", test_no_callback_still_counts);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
