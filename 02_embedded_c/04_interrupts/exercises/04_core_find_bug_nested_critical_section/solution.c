/*
 * Solution 04 - Find the bug: the critical section that ends too early
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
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

/* ===================== SOLUTION ===================== */

#define LOG_SIZE 16u
static uint16_t s_log[LOG_SIZE];
static uint32_t s_log_head;

/* Bug was: each critical section ended with an unconditional irq_enable(),
 * so log_event() unmasked interrupts in the middle of flash_program_word's
 * critical section. Save PRIMASK on entry and restore it on exit, so
 * sections nest. */

void log_event(uint16_t code) {
    uint32_t saved = primask_get();
    irq_disable();
    s_log[s_log_head % LOG_SIZE] = code;
    s_log_head++;
    primask_set(saved);
}

void flash_program_word(uint32_t addr, uint32_t value) {
    uint32_t saved = primask_get();
    irq_disable();
    flash_hw_step(1, addr, value); /* unlock */
    log_event(0x0F01);
    flash_hw_step(2, addr, value); /* program */
    flash_hw_step(3, addr, value); /* lock */
    primask_set(saved);
}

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
