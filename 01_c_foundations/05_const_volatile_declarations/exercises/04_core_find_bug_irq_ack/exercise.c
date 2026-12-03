/*
 * Exercise 04 - core (15 min) - Find the bug: the interrupt acknowledge that loses events
 *
 * A peripheral has a read-only pending-flags register ISR and a write-1-to-clear register ICR.
 * Writing a 1 to bit n of ICR clears pending bit n in ISR. Writing 0 leaves it alone. Many
 * STM32 peripherals work like this.
 *
 * The RX handler below works on the bench. In the field, transmit-complete and error events are
 * occasionally never handled. Fix exercise.c without changing the signature.
 *
 *     typedef struct {
 *         volatile const uint32_t ISR;  // pending flags, read-only
 *         volatile uint32_t ICR;        // write 1 to clear a flag
 *     } irq_regs_t;
 *
 *     #define IRQ_RX  (1u << 0)
 *     #define IRQ_TX  (1u << 1)
 *     #define IRQ_ERR (1u << 3)
 *
 *     // If RX is pending: acknowledge RX (and only RX), return true. Else return false.
 *     bool handle_rx_irq(irq_regs_t *r);
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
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

/* ===================== YOUR CODE ===================== */

bool handle_rx_irq(irq_regs_t *r) {
    const uint32_t pending = r->ISR;
    if ((pending & IRQ_RX) != 0u) {
        r->ICR = pending; /* acknowledge */
        return true;
    }
    return false;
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

/*
 * HINTS (read one at a time)
 *
 * 1. What value is written to ICR when RX and TX are both pending at the same moment?
 *
 * 2. With write-1-to-clear registers you write exactly the bits you have handled, never a value
 *    you read back.
 *
 * 3. r->ICR = IRQ_RX; and nothing else. Also note that ISR is const volatile: the compiler stops
 *    you writing it, but it can't stop you clearing it indirectly through ICR.
 */
