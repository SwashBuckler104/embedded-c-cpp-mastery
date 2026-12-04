/*
 * Solution 05 - Find the bug: the 1 kHz tick that counts 2 kHz
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#define TIM2_SR 0x40000010u
#define TIM_SR_UIF 0x1u

/* Provided by the platform (modelled by the checks). */
uint32_t reg_read(uint32_t addr);
void reg_write(uint32_t addr, uint32_t value);
void cpu_dsb(void);

/* ===================== SOLUTION ===================== */

static volatile uint32_t s_ticks;

void TIM2_IRQHandler(void) {
    s_ticks++;
    reg_write(TIM2_SR, ~TIM_SR_UIF); /* UIF is cleared by writing 0 to it */
    cpu_dsb(); /* the clear must reach the timer before the exception returns */
}

uint32_t ticks(void) { return s_ticks; }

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

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

/* ---- model: a one-entry write buffer in front of the timer ---- */
static uint32_t g_sr;          /* the timer's status register, as the timer sees it */
static bool g_pending_write;
static uint32_t g_pending_addr, g_pending_value;

static void drain(void) {
    if (g_pending_write) {
        if (g_pending_addr == TIM2_SR) {
            g_sr &= g_pending_value; /* rc_w0: written zeros clear bits */
        }
        g_pending_write = false;
    }
}

uint32_t reg_read(uint32_t addr) {
    drain(); /* a read from the peripheral bus waits for earlier writes */
    return addr == TIM2_SR ? g_sr : 0u;
}

void reg_write(uint32_t addr, uint32_t value) {
    drain(); /* the buffer holds one write: the next one pushes it out */
    g_pending_write = true;
    g_pending_addr = addr;
    g_pending_value = value;
}

void cpu_dsb(void) { drain(); }

/* The NVIC: on exception return, if the line is still high, the handler runs again. */
static unsigned run_interrupt(void) {
    unsigned entries = 0;
    g_sr |= TIM_SR_UIF; /* the timer overflows */
    while ((g_sr & TIM_SR_UIF) != 0u && entries < 10u) {
        TIM2_IRQHandler();
        entries++;
    }
    drain(); /* later bus activity eventually completes the write */
    return entries;
}

static void test_one_entry_per_overflow(void) {
    const uint32_t before = ticks();
    unsigned total_entries = 0;
    for (int ms = 0; ms < 100; ms++) {
        total_entries += run_interrupt();
    }
    check_eq((uintmax_t)total_entries, 100u, __LINE__);
    check_eq((uintmax_t)(ticks() - before), 100u, __LINE__);
}

int main(void) {
    run("one entry per overflow", test_one_entry_per_overflow);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
