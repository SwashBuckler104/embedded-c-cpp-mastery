/*
 * Exercise 04 - core (15 min) - Find the bug: the critical section that ends too early
 *
 * A flash driver protects its write sequence with a critical section, and so does the logger it
 * calls. On the target these map to cpsid i / cpsie i. Here irq_disable(), irq_enable() and
 * primask_get()/primask_set() are provided in the CHECKS section, which simulates PRIMASK and
 * records
 * whether interrupts were masked during each step of the flash sequence.
 *
 *     void flash_program_word(uint32_t addr, uint32_t value);   // must run with interrupts masked
 *     // called from both masked and unmasked code
 *     void log_event(uint16_t code);
 *
 * The flash controller occasionally reports a sequence error when an interrupt fires mid-write.
 * The sequence looks fully protected. Find the bug in exercise.c and fix it, so that the
 * critical sections nest correctly.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stdint.h>
#include <stdio.h>

/* Simulated core, provided in the CHECKS section (cpsid i / cpsie i / mrs / msr on target). */
void irq_disable(void);
void irq_enable(void);
uint32_t primask_get(void);
void primask_set(uint32_t primask);
/* Simulated flash controller step, provided in the CHECKS section. */
void flash_hw_step(int step, uint32_t addr, uint32_t value);

/* ===================== YOUR CODE ===================== */

#define LOG_SIZE 16u
static uint16_t s_log[LOG_SIZE];
static uint32_t s_log_head;

void log_event(uint16_t code) {
    irq_disable();
    s_log[s_log_head % LOG_SIZE] = code;
    s_log_head++;
    irq_enable();
}

void flash_program_word(uint32_t addr, uint32_t value) {
    irq_disable();
    flash_hw_step(1, addr, value); /* unlock */
    log_event(0x0F01);
    flash_hw_step(2, addr, value); /* program */
    flash_hw_step(3, addr, value); /* lock */
    irq_enable();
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

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

/* --- simulated core and flash controller ------------------------------- */
static uint32_t g_primask; /* 1 = interrupts masked */
static int g_unmasked_steps;
static int g_steps;

void irq_disable(void) { g_primask = 1; }
void irq_enable(void) { g_primask = 0; }
uint32_t primask_get(void) { return g_primask; }
void primask_set(uint32_t primask) { g_primask = primask & 1u; }

void flash_hw_step(int step, uint32_t addr, uint32_t value) {
    (void)step;
    (void)addr;
    (void)value;
    g_steps++;
    if (!g_primask) {
        g_unmasked_steps++; /* an interrupt could have fired here */
    }
}

static void test_whole_flash_sequence_runs_masked(void) {
    g_primask = 0;
    g_unmasked_steps = g_steps = 0;
    flash_program_word(0x08010000u, 0xDEADBEEFu);
    check_eq((uintmax_t)g_steps, 3, __LINE__);
    check_eq((uintmax_t)g_unmasked_steps, 0, __LINE__);
    check_eq((uintmax_t)g_primask, 0, __LINE__); /* interrupts back on afterwards */
}

static void test_logging_from_unmasked_code_restores_unmasked(void) {
    g_primask = 0;
    log_event(1);
    check_eq((uintmax_t)g_primask, 0, __LINE__);
}

static void test_called_from_inside_a_caller_critical_section(void) {
    g_primask = 1; /* e.g. called from code that already masked interrupts */
    g_unmasked_steps = g_steps = 0;
    flash_program_word(0x08010004u, 1);
    check_eq((uintmax_t)g_unmasked_steps, 0, __LINE__);
    check_eq((uintmax_t)g_primask, 1, __LINE__); /* must NOT re-enable on the caller's behalf */
    log_event(2);
    check_eq((uintmax_t)g_primask, 1, __LINE__);
}

int main(void) {
    run("whole flash sequence runs masked", test_whole_flash_sequence_runs_masked);
    run("logging from unmasked code restores unmasked",
        test_logging_from_unmasked_code_restores_unmasked);
    run("called from inside a caller critical section",
        test_called_from_inside_a_caller_critical_section);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. What is the interrupt state just after log_event returns, when it was called with interrupts
 *    already masked?
 *
 * 2. log_event ends with irq_enable(), which unmasks interrupts unconditionally, including in the
 *    middle of the caller's critical section.
 *
 * 3. Save and restore: uint32_t saved = primask_get(); irq_disable(); ...; primask_set(saved);.
 *    Never call a bare "enable" at the end of a critical section that might be nested.
 */
