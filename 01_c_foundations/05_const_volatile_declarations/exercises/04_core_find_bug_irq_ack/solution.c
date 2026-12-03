/*
 * Solution 04 - Find the bug: the interrupt acknowledge that loses events
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    volatile const uint32_t ISR;
    volatile uint32_t ICR;
} irq_regs_t;
#define IRQ_RX (1u << 0)
#define IRQ_TX (1u << 1)
#define IRQ_ERR (1u << 3)

/* ===================== SOLUTION ===================== */

bool handle_rx_irq(irq_regs_t *r) {
    if ((r->ISR & IRQ_RX) != 0u) {
        r->ICR = IRQ_RX; /* clear only what this handler serviced */
        return true;
    }
    return false;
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

/* Simulated peripheral. The register block is stored as plain words, and the
 * driver sees it through the irq_regs_t view (const ISR). After each call we
 * apply the write-1-to-clear semantics in "hardware". */
static union {
    uint32_t words[2];
    irq_regs_t regs;
} s_hw;

static void hw_set_pending(uint32_t flags) {
    s_hw.words[0] = flags;
    s_hw.words[1] = 0;
}
static uint32_t hw_after_ack(void) { return s_hw.words[0] & ~s_hw.words[1]; }

static void test_rx_only(void) {
    hw_set_pending(IRQ_RX);
    check(handle_rx_irq(&s_hw.regs), __LINE__);
    check_eq((uintmax_t)s_hw.words[1], (uintmax_t)IRQ_RX, __LINE__);
    check_eq((uintmax_t)hw_after_ack(), 0, __LINE__);
}

static void test_rx_with_tx_and_error_pending(void) {
    hw_set_pending(IRQ_RX | IRQ_TX | IRQ_ERR);
    check(handle_rx_irq(&s_hw.regs), __LINE__);
    check_eq((uintmax_t)s_hw.words[1], (uintmax_t)IRQ_RX, __LINE__);
    /* TX and ERR are still pending, for their own handlers */
    check_eq((uintmax_t)hw_after_ack(), (uintmax_t)(IRQ_TX | IRQ_ERR), __LINE__);
}

static void test_no_rx_pending(void) {
    hw_set_pending(IRQ_TX);
    check(!handle_rx_irq(&s_hw.regs), __LINE__);
    check_eq((uintmax_t)s_hw.words[1], 0, __LINE__); /* nothing written */
    check_eq((uintmax_t)hw_after_ack(), (uintmax_t)IRQ_TX, __LINE__);
}

int main(void) {
    run("rx only", test_rx_only);
    run("rx with tx and error pending", test_rx_with_tx_and_error_pending);
    run("no rx pending", test_no_rx_pending);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
