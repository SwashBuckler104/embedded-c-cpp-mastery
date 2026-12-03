/*
 * Solution 05 - Mask by priority with BASEPRI
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

typedef struct {
    uint8_t basepri;
    uint8_t primask;
} core_mask_t;

/* ===================== SOLUTION ===================== */

uint8_t prio_byte(uint32_t level, uint32_t bits) { return (uint8_t)((level << (8u - bits)) & 0xFFu); }

bool irq_is_masked(const core_mask_t *c, uint8_t irq_prio_byte) {
    return c->primask != 0u || (c->basepri != 0u && irq_prio_byte >= c->basepri);
}

uint8_t basepri_raise(core_mask_t *c, uint8_t threshold) {
    uint8_t old = c->basepri;
    /* BASEPRI_MAX: only ever increases the masking (lower non-zero value). */
    if (threshold != 0u && (c->basepri == 0u || threshold < c->basepri)) {
        c->basepri = threshold;
    }
    return old;
}

void basepri_restore(core_mask_t *c, uint8_t old) { c->basepri = old; }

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

static void test_priority_bytes(void) {
    check_eq((uintmax_t)prio_byte(5, 4), 0x50, __LINE__);
    check_eq((uintmax_t)prio_byte(0, 4), 0x00, __LINE__);
    check_eq((uintmax_t)prio_byte(15, 4), 0xF0, __LINE__);
    check_eq((uintmax_t)prio_byte(3, 3), 0x60, __LINE__);
}

static void test_basepri_zero_masks_nothing(void) {
    core_mask_t c = {0, 0};
    for (unsigned lvl = 0; lvl < 16; lvl++) {
        check(!irq_is_masked(&c, prio_byte(lvl, 4)), __LINE__);
    }
}

static void test_basepri_masks_at_and_below_the_threshold_priority(void) {
    core_mask_t c = {0, 0};
    basepri_raise(&c, prio_byte(5, 4)); /* like configMAX_SYSCALL_INTERRUPT_PRIORITY = 5 */
    check(!irq_is_masked(&c, prio_byte(0, 4)), __LINE__); /* urgent ISRs keep running */
    check(!irq_is_masked(&c, prio_byte(4, 4)), __LINE__);
    check(irq_is_masked(&c, prio_byte(5, 4)), __LINE__);
    check(irq_is_masked(&c, prio_byte(15, 4)), __LINE__);
}

static void test_primask_masks_everything(void) {
    core_mask_t c = {0, 1};
    check(irq_is_masked(&c, prio_byte(0, 4)), __LINE__);
}

static void test_nested_raise_never_weakens_masking(void) {
    core_mask_t c = {0, 0};
    uint8_t outer = basepri_raise(&c, prio_byte(5, 4));
    uint8_t inner = basepri_raise(&c, prio_byte(8, 4)); /* would unmask 5..7: ignored */
    check_eq((uintmax_t)c.basepri, (uintmax_t)prio_byte(5, 4), __LINE__);
    check(irq_is_masked(&c, prio_byte(6, 4)), __LINE__);
    uint8_t inner2 = basepri_raise(&c, prio_byte(2, 4)); /* stricter: applied */
    check_eq((uintmax_t)c.basepri, (uintmax_t)prio_byte(2, 4), __LINE__);
    basepri_restore(&c, inner2);
    basepri_restore(&c, inner);
    check_eq((uintmax_t)c.basepri, (uintmax_t)prio_byte(5, 4), __LINE__);
    basepri_restore(&c, outer);
    check_eq((uintmax_t)c.basepri, 0, __LINE__);
    /* writing 0 through BASEPRI_MAX does nothing */
    check_eq((uintmax_t)basepri_raise(&c, 0), 0, __LINE__);
    check_eq((uintmax_t)c.basepri, 0, __LINE__);
}

int main(void) {
    run("priority bytes", test_priority_bytes);
    run("basepri zero masks nothing", test_basepri_zero_masks_nothing);
    run("basepri masks at and below the threshold priority",
        test_basepri_masks_at_and_below_the_threshold_priority);
    run("primask masks everything", test_primask_masks_everything);
    run("nested raise never weakens masking", test_nested_raise_never_weakens_masking);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
