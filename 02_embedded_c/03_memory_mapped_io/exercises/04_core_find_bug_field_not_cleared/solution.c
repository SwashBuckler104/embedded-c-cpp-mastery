/*
 * Solution 04 - Find the bug: the mode that can only ever go up
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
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

/* ===================== SOLUTION ===================== */

/* Bug was: OR can only set bits, so a field could never be lowered. Clear
 * the field, then insert the (masked) new value. */

void drv_set_mode(drv_regs_t *d, uint32_t mode) {
    d->CR = (d->CR & ~DRV_CR_MODE_Msk) | ((mode << DRV_CR_MODE_Pos) & DRV_CR_MODE_Msk);
}

void drv_set_current(drv_regs_t *d, uint32_t steps) {
    d->CR = (d->CR & ~DRV_CR_CURRENT_Msk) | ((steps << DRV_CR_CURRENT_Pos) & DRV_CR_CURRENT_Msk);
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
