/*
 * Solution 02 - Write a register map from a datasheet table
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== SOLUTION ===================== */

typedef struct {
    volatile uint32_t SR;       /* 0x00 status (rc_w0) */
    volatile uint32_t CR1;      /* 0x04 */
    volatile uint32_t CR2;      /* 0x08 */
    volatile uint32_t SMPR;     /* 0x0C */
    uint32_t RESERVED0[4];      /* 0x10-0x1F */
    volatile uint16_t HTR;      /* 0x20 */
    uint16_t RESERVED1;         /* 0x22 */
    volatile uint16_t LTR;      /* 0x24 */
    uint16_t RESERVED2;         /* 0x26 */
    volatile uint32_t SQR[3];   /* 0x28-0x33 */
    uint32_t RESERVED3[6];      /* 0x34-0x4B */
    volatile const uint32_t DR; /* 0x4C read-only */
} adc_regs_t;

_Static_assert(offsetof(adc_regs_t, HTR) == 0x20, "HTR");
_Static_assert(offsetof(adc_regs_t, LTR) == 0x24, "LTR");
_Static_assert(offsetof(adc_regs_t, SQR) == 0x28, "SQR");
_Static_assert(offsetof(adc_regs_t, DR) == 0x4C, "DR");
_Static_assert(sizeof(adc_regs_t) == 0x50, "size");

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

static void test_offsets_match_the_datasheet(void) {
    check_eq((uintmax_t)offsetof(adc_regs_t, SR), 0x00, __LINE__);
    check_eq((uintmax_t)offsetof(adc_regs_t, CR1), 0x04, __LINE__);
    check_eq((uintmax_t)offsetof(adc_regs_t, CR2), 0x08, __LINE__);
    check_eq((uintmax_t)offsetof(adc_regs_t, SMPR), 0x0C, __LINE__);
    check_eq((uintmax_t)offsetof(adc_regs_t, HTR), 0x20, __LINE__);
    check_eq((uintmax_t)offsetof(adc_regs_t, LTR), 0x24, __LINE__);
    check_eq((uintmax_t)offsetof(adc_regs_t, SQR), 0x28, __LINE__);
    check_eq((uintmax_t)offsetof(adc_regs_t, DR), 0x4C, __LINE__);
    check_eq((uintmax_t)(sizeof(adc_regs_t)), 0x50, __LINE__);
    check_eq((uintmax_t)(sizeof(((adc_regs_t *)0)->HTR)), 2, __LINE__);
}

int main(void) {
    run("offsets match the datasheet", test_offsets_match_the_datasheet);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
