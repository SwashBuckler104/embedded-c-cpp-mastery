/*
 * Exercise 04 - core (10-15 min) - Find the bug: the mode that can only ever go up
 *
 * A motor driver's control register packs several fields:
 *
 *      CR (rw):  bits 0-1 MODE (0 off, 1 coast, 2 brake, 3 drive)
 *                bits 4-7 CURRENT_LIMIT (0-15, 0.5 A per step)
 *                bit  8   ENABLE
 *
 *     void drv_set_mode(drv_regs_t *d, uint32_t mode);       // 0..3
 *     void drv_set_current(drv_regs_t *d, uint32_t steps);   // 0..15
 *
 * Bench tests set a mode once and pass. In the field, switching from "drive" (3) to "coast" (1)
 * leaves the motor driving, and lowering the current limit doesn't lower it. Find the bug in
 * exercise.c.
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
    volatile uint32_t CR;
} drv_regs_t;
#define DRV_CR_MODE_Pos 0u
#define DRV_CR_MODE_Msk (3u << DRV_CR_MODE_Pos)
#define DRV_CR_CURRENT_Pos 4u
#define DRV_CR_CURRENT_Msk (15u << DRV_CR_CURRENT_Pos)
#define DRV_CR_ENABLE_Msk (1u << 8)

/* ===================== YOUR CODE ===================== */

void drv_set_mode(drv_regs_t *d, uint32_t mode) { d->CR |= mode << DRV_CR_MODE_Pos; }

void drv_set_current(drv_regs_t *d, uint32_t steps) { d->CR |= steps << DRV_CR_CURRENT_Pos; }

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

static void test_mode_can_go_down(void) {
    drv_regs_t d = {DRV_CR_ENABLE_Msk};
    drv_set_mode(&d, 3);
    check_eq((uintmax_t)(d.CR & DRV_CR_MODE_Msk), 3, __LINE__);
    drv_set_mode(&d, 1);
    check_eq((uintmax_t)(d.CR & DRV_CR_MODE_Msk), 1, __LINE__);
    drv_set_mode(&d, 0);
    check_eq((uintmax_t)(d.CR & DRV_CR_MODE_Msk), 0, __LINE__);
    check(d.CR & DRV_CR_ENABLE_Msk, __LINE__); /* other fields untouched */
}

static void test_current_limit_can_be_lowered(void) {
    drv_regs_t d = {0};
    drv_set_current(&d, 15);
    drv_set_current(&d, 4);
    check_eq((uintmax_t)((d.CR & DRV_CR_CURRENT_Msk) >> DRV_CR_CURRENT_Pos), 4, __LINE__);
}

static void test_out_of_range_values_dont_spill(void) {
    drv_regs_t d = {0};
    drv_set_mode(&d, 2);
    drv_set_current(&d, 0x1F); /* bit 4 of the value would hit ENABLE */
    check_eq((uintmax_t)(d.CR & DRV_CR_ENABLE_Msk), 0, __LINE__);
    check_eq((uintmax_t)(d.CR & DRV_CR_MODE_Msk), 2, __LINE__);
    drv_set_mode(&d, 7); /* bit 2 of the value would hit reserved bit 2 */
    check_eq((uintmax_t)(d.CR & 0x4u), 0, __LINE__);
}

int main(void) {
    run("mode can go down", test_mode_can_go_down);
    run("current limit can be lowered", test_current_limit_can_be_lowered);
    run("out of range values dont spill", test_out_of_range_values_dont_spill);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. What does CR |= value << shift do to bits that are already 1?
 *
 * 2. OR can only set bits. 3 (binary 11) OR 1 (binary 01) is still 3.
 *
 * 3. Clear the field, then insert: CR = (CR & ~MASK) | ((value << POS) & MASK). Mask the value
 *    too, so an out-of-range argument can't spill into neighbouring fields.
 */
