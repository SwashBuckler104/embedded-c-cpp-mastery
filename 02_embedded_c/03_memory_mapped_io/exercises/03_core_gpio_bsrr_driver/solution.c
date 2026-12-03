/*
 * Solution 03 - A GPIO driver that never read-modify-writes the output register
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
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

/* ===================== SOLUTION ===================== */

void gpio_set(gpio_regs_t *g, uint16_t pins) { mmio_write(&g->BSRR, pins); }

void gpio_clear(gpio_regs_t *g, uint16_t pins) { mmio_write(&g->BSRR, (uint32_t)pins << 16); }

void gpio_write_masked(gpio_regs_t *g, uint16_t mask, uint16_t value) {
    uint32_t set = (uint32_t)(mask & value);
    uint32_t reset = (uint32_t)(mask & (uint16_t)~value);
    mmio_write(&g->BSRR, reset << 16 | set);
}

void gpio_toggle(gpio_regs_t *g, uint16_t pins) {
    uint32_t odr = mmio_read(&g->ODR);
    uint32_t high = odr & pins;          /* currently high: reset them */
    uint32_t low = ~odr & pins & 0xFFFFu; /* currently low: set them */
    mmio_write(&g->BSRR, high << 16 | low);
}

bool gpio_read_input(const gpio_regs_t *g, unsigned pin) {
    return pin < 16u && ((mmio_read(&g->IDR) >> pin) & 1u) != 0u;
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
