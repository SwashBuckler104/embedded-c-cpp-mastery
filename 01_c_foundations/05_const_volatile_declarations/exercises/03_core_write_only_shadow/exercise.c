/*
 * Exercise 03 - core (20 min) - Drive a write-only register through a shadow copy
 *
 * Some output latches and DAC/LED-driver registers are write-only. Reading them returns garbage
 * (or an unrelated status). So *reg |= mask can't be used to set one pin: the read half of that
 * read-modify-write returns junk.
 *
 * The standard fix is a shadow copy in RAM. Every change is applied to the shadow and the whole
 * shadow is then written to the register. The register is never read.
 *
 *     typedef struct {
 *         volatile uint32_t *reg; // write-only output latch
 *         uint32_t shadow;        // last value written
 *     } wo_port_t;
 *
 *     // writes initial to the register and the shadow
 *     void     wo_port_init(wo_port_t *p, volatile uint32_t *reg, uint32_t initial);
 *     void     wo_port_set(wo_port_t *p, uint32_t mask);
 *     void     wo_port_clear(wo_port_t *p, uint32_t mask);
 *     void     wo_port_toggle(wo_port_t *p, uint32_t mask);
 *     // replaces the bits in mask with value; bits outside mask are kept
 *     void     wo_port_write_field(wo_port_t *p, uint32_t mask, uint32_t value);
 *     uint32_t wo_port_get(const wo_port_t *p);   // from the shadow, never the register
 *
 * RULES
 *   - Never read *p->reg. The checks fill the register with junk before every call to catch it.
 *   - Each modifying call performs exactly one register write.
 *   - wo_port_write_field: bits of value outside mask are ignored.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stdint.h>
#include <stdio.h>

typedef struct {
    volatile uint32_t *reg;
    uint32_t shadow;
} wo_port_t;

/* ===================== YOUR CODE ===================== */

void wo_port_init(wo_port_t *p, volatile uint32_t *reg, uint32_t initial) {
    p->reg = reg;
    p->shadow = initial;
    /* TODO: write the initial value to the register */
}

void wo_port_set(wo_port_t *p, uint32_t mask) {
    *p->reg |= mask; /* TODO: wrong - this reads a write-only register */
}

void wo_port_clear(wo_port_t *p, uint32_t mask) {
    (void)p;
    (void)mask; /* TODO */
}

void wo_port_toggle(wo_port_t *p, uint32_t mask) {
    (void)p;
    (void)mask; /* TODO */
}

void wo_port_write_field(wo_port_t *p, uint32_t mask, uint32_t value) {
    (void)p;
    (void)mask;
    (void)value; /* TODO */
}

uint32_t wo_port_get(const wo_port_t *p) {
    (void)p;
    return 0; /* TODO */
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

static volatile uint32_t s_latch;
#define JUNK 0xA5A5F00Fu

/* Reads of a write-only register return garbage: simulate by poisoning it. */
static void poison(void) { s_latch = JUNK; }

static void test_init_writes_register(void) {
    wo_port_t p;
    poison();
    wo_port_init(&p, &s_latch, 0x0000000Fu);
    check_eq((uintmax_t)s_latch, 0x0000000Fu, __LINE__);
    check_eq((uintmax_t)wo_port_get(&p), 0x0000000Fu, __LINE__);
}

static void test_set_clear_toggle_never_read_register(void) {
    wo_port_t p;
    wo_port_init(&p, &s_latch, 0);
    poison();
    wo_port_set(&p, 0x11u);
    check_eq((uintmax_t)s_latch, 0x11u, __LINE__);
    poison();
    wo_port_set(&p, 0x100u);
    check_eq((uintmax_t)s_latch, 0x111u, __LINE__);
    poison();
    wo_port_clear(&p, 0x10u);
    check_eq((uintmax_t)s_latch, 0x101u, __LINE__);
    poison();
    wo_port_toggle(&p, 0x3u);
    check_eq((uintmax_t)s_latch, 0x102u, __LINE__);
    check_eq((uintmax_t)wo_port_get(&p), 0x102u, __LINE__);
}

static void test_write_field_keeps_other_bits(void) {
    wo_port_t p;
    wo_port_init(&p, &s_latch, 0xFFFF0000u);
    poison();
    wo_port_write_field(&p, 0x0000FF00u, 0x12345678u); /* only 0x56 lands */
    check_eq((uintmax_t)s_latch, 0xFFFF5600u, __LINE__);
    poison();
    wo_port_write_field(&p, 0xF0000000u, 0u);
    check_eq((uintmax_t)s_latch, 0x0FFF5600u, __LINE__);
}

static void test_get_uses_shadow_not_register(void) {
    wo_port_t p;
    wo_port_init(&p, &s_latch, 0x5u);
    poison();
    check_eq((uintmax_t)wo_port_get(&p), 0x5u, __LINE__);
}

int main(void) {
    run("init writes register", test_init_writes_register);
    run("set clear toggle never read register", test_set_clear_toggle_never_read_register);
    run("write field keeps other bits", test_write_field_keeps_other_bits);
    run("get uses shadow not register", test_get_uses_shadow_not_register);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Every function is "update p->shadow, then *p->reg = p->shadow;".
 *
 * 2. Field write: shadow = (shadow & ~mask) | (value & mask).
 *
 * 3. If an ISR also changes the same port, the shadow update and the register write together form
 *    a critical section. See 04_concurrency_and_rtos/02_volatile_is_not_atomic.
 */
