/*
 * Exercise 03 - core (25-30 min) - A GPIO driver that never read-modify-writes the output register
 *
 * An STM32-style GPIO port has an output data register ODR and a write-only bit set/reset
 * register BSRR: writing bit n (0-15) sets pin n, and writing bit n + 16 resets it. Bits
 * written as 0 change nothing. One BSRR write changes any number of pins atomically: no
 * read-modify-write, so an interrupt that drives other pins of the same port can never be
 * undone.
 *
 *     typedef struct {
 *         volatile uint32_t MODER, OTYPER, OSPEEDR, PUPDR;   // 0x00-0x0C
 *         volatile const uint32_t IDR;                       // 0x10 input
 *         volatile uint32_t ODR;                             // 0x14 output
 *         volatile uint32_t BSRR;                            // 0x18 write-only set/reset
 *     } gpio_regs_t;
 *
 *     void gpio_set(gpio_regs_t *g, uint16_t pins);                    // drive pins high
 *     void gpio_clear(gpio_regs_t *g, uint16_t pins);                  // drive pins low
 *     // pins in mask take value's bits
 *     void gpio_write_masked(gpio_regs_t *g, uint16_t mask, uint16_t value);
 *     void gpio_toggle(gpio_regs_t *g, uint16_t pins);                 // invert pins
 *     bool gpio_read_input(const gpio_regs_t *g, unsigned pin);
 *
 * Access registers only through mmio_read and mmio_write (declared above). The checks
 * implements them to behave like the hardware (a BSRR write updates ODR, a direct write to ODR
 * is recorded as a violation) and to count accesses.
 *
 * RULES
 *   - Every function that changes outputs performs exactly one mmio_write, to BSRR.
 *   - gpio_set, gpio_clear and gpio_write_masked don't read any register.
 *   - gpio_toggle may read ODR once (it needs the current levels), then makes one BSRR write.
 *   - Never write ODR directly.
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
    volatile uint32_t MODER, OTYPER, OSPEEDR, PUPDR;
    volatile const uint32_t IDR;
    volatile uint32_t ODR;
    volatile uint32_t BSRR;
} gpio_regs_t;

/* Register access layer: one-instruction inlines on target, simulated in the checks. */
uint32_t mmio_read(const volatile uint32_t *reg);
void mmio_write(volatile uint32_t *reg, uint32_t value);

/* ===================== YOUR CODE ===================== */

/* TODO: these "work" on plain RAM but read-modify-write ODR. Rewrite them
 * with single BSRR writes. */

void gpio_set(gpio_regs_t *g, uint16_t pins) { mmio_write(&g->ODR, mmio_read(&g->ODR) | pins); }

void gpio_clear(gpio_regs_t *g, uint16_t pins) {
    mmio_write(&g->ODR, mmio_read(&g->ODR) & ~(uint32_t)pins);
}

void gpio_write_masked(gpio_regs_t *g, uint16_t mask, uint16_t value) {
    mmio_write(&g->ODR, (mmio_read(&g->ODR) & ~(uint32_t)mask) | (value & mask));
}

void gpio_toggle(gpio_regs_t *g, uint16_t pins) { mmio_write(&g->ODR, mmio_read(&g->ODR) ^ pins); }

bool gpio_read_input(const gpio_regs_t *g, unsigned pin) {
    return (mmio_read(&g->IDR) >> pin) & 1u;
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

/* --- simulated GPIO port -------------------------------------------------- */
static gpio_regs_t g_port;
static unsigned g_reads, g_writes, g_odr_writes, g_bsrr_writes;

uint32_t mmio_read(const volatile uint32_t *reg) {
    g_reads++;
    if (reg == &g_port.BSRR) {
        return 0; /* write-only: reads as zero */
    }
    return *reg;
}

void mmio_write(volatile uint32_t *reg, uint32_t value) {
    g_writes++;
    if (reg == &g_port.BSRR) {
        g_bsrr_writes++;
        uint32_t set = value & 0xFFFFu;
        uint32_t reset = value >> 16;
        g_port.ODR = (g_port.ODR & ~reset) | set; /* set wins when both are written */
        return;
    }
    if (reg == &g_port.ODR) {
        g_odr_writes++;
    }
    *reg = value;
}

static void reset_port(uint32_t odr) {
    memset((void *)&g_port, 0, sizeof g_port);
    g_port.ODR = odr;
    g_reads = g_writes = g_odr_writes = g_bsrr_writes = 0;
}

static void test_set_and_clear_are_single_blind_writes(void) {
    reset_port(0x00F0u);
    gpio_set(&g_port, 0x0003u);
    check_eq((uintmax_t)g_port.ODR, 0x00F3u, __LINE__);
    gpio_clear(&g_port, 0x0030u);
    check_eq((uintmax_t)g_port.ODR, 0x00C3u, __LINE__);
    check_eq((uintmax_t)g_reads, 0, __LINE__);
    check_eq((uintmax_t)g_bsrr_writes, 2, __LINE__);
    check_eq((uintmax_t)g_odr_writes, 0, __LINE__);
}

static void test_masked_write_changes_only_masked_pins(void) {
    reset_port(0xA5A5u);
    gpio_write_masked(&g_port, 0x00FFu, 0x1234u); /* low byte becomes 0x34 */
    check_eq((uintmax_t)g_port.ODR, 0xA534u, __LINE__);
    check_eq((uintmax_t)g_reads, 0, __LINE__);
    check_eq((uintmax_t)g_writes, 1, __LINE__);
    check_eq((uintmax_t)g_odr_writes, 0, __LINE__);
}

static void test_toggle_reads_once_writes_once(void) {
    reset_port(0x0F0Fu);
    gpio_toggle(&g_port, 0x00FFu);
    check_eq((uintmax_t)g_port.ODR, 0x0FF0u, __LINE__);
    check_eq((uintmax_t)g_reads, 1, __LINE__);
    check_eq((uintmax_t)g_bsrr_writes, 1, __LINE__);
    check_eq((uintmax_t)g_odr_writes, 0, __LINE__);
}

static void test_an_isr_change_between_read_and_write_is_not_undone(void) {
    /* With BSRR, untouched pins can't be overwritten by a stale value. */
    reset_port(0x0000u);
    gpio_set(&g_port, 0x0001u);
    g_port.ODR |= 0x8000u; /* "ISR" drives pin 15 */
    gpio_clear(&g_port, 0x0001u);
    check_eq((uintmax_t)g_port.ODR, 0x8000u, __LINE__);
}

static void test_read_input(void) {
    reset_port(0);
    *(volatile uint32_t *)&g_port.IDR = 0x0024u;
    check(gpio_read_input(&g_port, 2), __LINE__);
    check(!gpio_read_input(&g_port, 3), __LINE__);
    check(gpio_read_input(&g_port, 5), __LINE__);
}

int main(void) {
    run("set and clear are single blind writes", test_set_and_clear_are_single_blind_writes);
    run("masked write changes only masked pins", test_masked_write_changes_only_masked_pins);
    run("toggle reads once writes once", test_toggle_reads_once_writes_once);
    run("an isr change between read and write is not undone",
        test_an_isr_change_between_read_and_write_is_not_undone);
    run("read input", test_read_input);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Set: BSRR = pins. Clear: BSRR = (uint32_t)pins << 16.
 *
 * 2. Masked write in one go: set the mask bits that should be 1, and reset the mask bits that
 *    should be 0: ((uint32_t)(mask & ~value) << 16) | (mask & value).
 *
 * 3. Toggle: read ODR, and for the selected pins set those that are low and reset those that are
 *    high. If both a set and a reset bit are written for the same pin, the set wins on STM32, so
 *    build the word carefully.
 */
