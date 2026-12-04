/*
 * Exercise 05 - core (15 min) - Find the bug: the 1 kHz tick that counts 2 kHz
 *
 * A timer interrupt fires every millisecond and increments a tick counter. On a Cortex-M4 at
 * 168 MHz the counter runs at twice the expected rate, but only in the optimised build.
 * Stepping through in the debugger, everything looks right.
 *
 *     void TIM2_IRQHandler(void);  // increments the tick count, clears TIM2_SR's UIF flag
 *     uint32_t ticks(void);
 *
 * The checks model what happens on the bus: a write to a peripheral sits in the core's write
 * buffer and reaches the peripheral later, when a barrier forces it out, when the core reads a
 * peripheral register, or when the next peripheral write pushes it. The exception return
 * doesn't wait for it. If the peripheral's interrupt line is still asserted when the handler
 * returns, the NVIC takes the interrupt again.
 *
 * Find the bug in exercise.c and fix it.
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

#define TIM2_SR 0x40000010u
#define TIM_SR_UIF 0x1u

/* Provided by the platform (modelled by the checks). */
uint32_t reg_read(uint32_t addr);
void reg_write(uint32_t addr, uint32_t value);
void cpu_dsb(void);

/* ===================== YOUR CODE ===================== */

static volatile uint32_t s_ticks;

void TIM2_IRQHandler(void) {
    s_ticks++;
    reg_write(TIM2_SR, ~TIM_SR_UIF); /* UIF is cleared by writing 0 to it */
}

uint32_t ticks(void) { return s_ticks; }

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

/*
 * HINTS (read one at a time)
 *
 * 1. The flag clear is the handler's last instruction. Has it reached the timer by the time the
 *    handler returns?
 *
 * 2. Make the clear complete before returning: a DSB after it, or a read back of the same
 *    peripheral's register. The debugger hides the bug because stepping gives the write buffer all
 *    the time it needs to drain.
 */
