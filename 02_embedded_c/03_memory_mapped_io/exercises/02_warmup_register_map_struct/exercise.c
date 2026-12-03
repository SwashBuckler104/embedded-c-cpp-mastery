/*
 * Exercise 02 - warm-up (15 min) - Write a register map from a datasheet table
 *
 * Turn this (fictional but typical) ADC register table into a C struct in exercise/adc_regs.h.
 * The checks test every offset with offsetof, and the total size.
 *
 *   Offset     Name    Width   Access  Notes
 *   0x00       SR      32      rc_w0   status
 *   0x04       CR1     32      rw
 *   0x08       CR2     32      rw
 *   0x0C       SMPR    32      rw      sample time
 *   0x10-0x1F  -       -       -       reserved
 *   0x20       HTR     16      rw      high threshold, upper 16 bits of the word reserved
 *   0x24       LTR     16      rw      low threshold, upper 16 bits reserved
 *   0x28       SQR[3]  3 x 32  rw      sequence registers 1-3
 *   0x34-0x4B  -       -       -       reserved
 *   0x4C       DR      32      r       data (read-only)
 *
 *     typedef struct { ... } adc_regs_t;   // sizeof(adc_regs_t) == 0x50
 *
 * RULES
 *   - Every register is volatile, and read-only ones are volatile const.
 *   - Reserved space is explicit (uint32_t RESERVED0[n];), not left to the compiler.
 *   - 16-bit registers in 32-bit slots: declare volatile uint16_t HTR; plus a uint16_t reserved
 *     half-word, so LTR lands at 0x24.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== YOUR CODE ===================== */

/* TODO: this layout ignores the reserved gaps and the 16-bit registers. */
typedef struct {
    volatile uint32_t SR;
    volatile uint32_t CR1;
    volatile uint32_t CR2;
    volatile uint32_t SMPR;
    volatile uint16_t HTR;
    volatile uint16_t LTR;
    volatile uint32_t SQR[3];
    volatile const uint32_t DR;
} adc_regs_t;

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

/*
 * HINTS (read one at a time)
 *
 * 1. 0x10 to 0x1F is 16 bytes, which is four uint32_t.
 *
 * 2. 0x34 to 0x4B is 24 bytes, which is six uint32_t.
 *
 * 3. Add _Static_assert(offsetof(adc_regs_t, DR) == 0x4C, "DR"); lines to the header: then a
 *    mistake fails the build, which is how production register headers should be written.
 */
