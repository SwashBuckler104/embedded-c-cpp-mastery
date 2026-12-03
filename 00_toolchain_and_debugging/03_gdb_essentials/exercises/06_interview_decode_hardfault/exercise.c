/*
 * Exercise 06 - interview (30-40 min) - Decode a Cortex-M HardFault
 *
 * "Your device resets with a HardFault in the field. How do you find out why?" A strong answer
 * is a fault handler that saves the stacked registers and the fault status registers to RAM
 * that survives the reset, plus a host tool that decodes them. Write the decoder.
 *
 * On exception entry, a Cortex-M3/M4/M7 pushes eight words onto the active stack. The System
 * Control Block holds the reasons:
 *
 *     // stacked by the hardware on exception entry
 *     typedef struct { uint32_t r0, r1, r2, r3, r12, lr, pc, xpsr; } exc_frame_t;
 *     // read from SCB->CFSR, SCB->HFSR, SCB->MMFAR, SCB->BFAR
 *     typedef struct { uint32_t cfsr, hfsr, mmfar, bfar; } fault_regs_t;
 *
 *     #define FAULT_MAX_REASONS 20
 *     typedef struct {
 *         const char *reasons[FAULT_MAX_REASONS];  // names of set bits, in the order below
 *         size_t count;
 *         bool has_fault_address;
 *         uint32_t fault_address;                 // MMFAR if MMARVALID, else BFAR if BFARVALID
 *         uint32_t pc, lr;                        // from the frame
 *         bool thumb_bit_clear;                   // xPSR bit 24 (T) == 0: the INVSTATE classic
 *     } fault_report_t;
 *
 *     void decode_fault(const fault_regs_t *regs, const exc_frame_t *frame, fault_report_t *out);
 *
 * Bits to decode, in this order:
 *
 *   Register  Bit  Name         Meaning
 *   HFSR      30   FORCED       a configurable fault escalated to HardFault
 *   HFSR      1    VECTTBL      bus fault reading the vector table
 *   CFSR      0    IACCVIOL     MPU: instruction fetch from a forbidden region
 *   CFSR      1    DACCVIOL     MPU: data access violation
 *   CFSR      3    MUNSTKERR    MPU fault on exception return unstacking
 *   CFSR      4    MSTKERR      MPU fault on exception entry stacking
 *   CFSR      8    IBUSERR      bus error on instruction fetch
 *   CFSR      9    PRECISERR    precise data bus error (BFAR valid if BFARVALID)
 *   CFSR      10   IMPRECISERR  imprecise data bus error (the stacked PC is after the culprit)
 *   CFSR      11   UNSTKERR     bus fault on unstacking
 *   CFSR      12   STKERR       bus fault on stacking (often a stack overflow)
 *   CFSR      16   UNDEFINSTR   undefined instruction
 *   CFSR      17   INVSTATE     invalid state, usually a branch to an address with bit 0 clear
 *   CFSR      18   INVPC        invalid EXC_RETURN value
 *   CFSR      19   NOCP         coprocessor (FPU) used while disabled
 *   CFSR      24   UNALIGNED    unaligned access trapped (UNALIGN_TRP set)
 *   CFSR      25   DIVBYZERO    integer divide by zero (DIV_0_TRP set)
 *
 * MMARVALID (CFSR bit 7) and BFARVALID (bit 15) aren't reasons: they say whether MMFAR or BFAR
 * holds a meaningful address.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -O0 exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    uint32_t r0, r1, r2, r3, r12, lr, pc, xpsr;
} exc_frame_t;
typedef struct {
    uint32_t cfsr, hfsr, mmfar, bfar;
} fault_regs_t;
#define FAULT_MAX_REASONS 20
typedef struct {
    const char *reasons[FAULT_MAX_REASONS];
    size_t count;
    bool has_fault_address;
    uint32_t fault_address;
    uint32_t pc, lr;
    bool thumb_bit_clear;
} fault_report_t;

/* ===================== YOUR CODE ===================== */

void decode_fault(const fault_regs_t *regs, const exc_frame_t *frame, fault_report_t *out) {
    /* TODO */
    (void)regs;
    (void)frame;
    memset(out, 0, sizeof *out);
}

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

static int check_str(const char *got, const char *want, int line) {
    if (got == NULL || want == NULL || strcmp(got, want) != 0) {
        printf("      line %d: got \"%s\", expected \"%s\"\n", line, got ? got : "(null)",
               want ? want : "(null)");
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

static const exc_frame_t kFrame = {.lr = 0x08001235u, .pc = 0x08001240u, .xpsr = 0x01000000u};

static void test_null_function_pointer_call(void) {
    /* Calling a NULL function pointer: branch to 0 with bit 0 clear. */
    fault_regs_t r = {.cfsr = 1u << 17, .hfsr = 1u << 30};
    exc_frame_t f = kFrame;
    f.pc = 0x00000000u;
    f.xpsr = 0x00000000u; /* T bit clear */
    fault_report_t rep;
    decode_fault(&r, &f, &rep);
    if (!check(rep.count == 2, __LINE__)) return;
    check_str(rep.reasons[0], "FORCED", __LINE__);
    check_str(rep.reasons[1], "INVSTATE", __LINE__);
    check(rep.thumb_bit_clear, __LINE__);
    check(!rep.has_fault_address, __LINE__);
    check_eq((uintmax_t)rep.pc, 0, __LINE__);
}

static void test_precise_bus_fault_with_address(void) {
    fault_regs_t r = {.cfsr = (1u << 9) | (1u << 15), .hfsr = 1u << 30, .bfar = 0x40023C14u};
    fault_report_t rep;
    decode_fault(&r, &kFrame, &rep);
    if (!check(rep.count == 2, __LINE__)) return;
    check_str(rep.reasons[1], "PRECISERR", __LINE__);
    check(rep.has_fault_address, __LINE__);
    check_eq((uintmax_t)rep.fault_address, 0x40023C14u, __LINE__);
    check_eq((uintmax_t)rep.pc, 0x08001240u, __LINE__);
    check_eq((uintmax_t)rep.lr, 0x08001235u, __LINE__);
    check(!rep.thumb_bit_clear, __LINE__);
}

static void test_mmfar_takes_priority_and_order_is_fixed(void) {
    fault_regs_t r = {
        .cfsr = (1u << 25) | (1u << 1) | (1u << 7) | (1u << 15) | (1u << 12),
        .mmfar = 0x20000000u,
        .bfar = 0x60000000u,
    };
    fault_report_t rep;
    decode_fault(&r, &kFrame, &rep);
    if (!check(rep.count == 3, __LINE__)) return;
    check_str(rep.reasons[0], "DACCVIOL", __LINE__);
    check_str(rep.reasons[1], "STKERR", __LINE__);
    check_str(rep.reasons[2], "DIVBYZERO", __LINE__);
    check_eq((uintmax_t)rep.fault_address, 0x20000000u, __LINE__);
}

static void test_valid_bits_are_not_reasons(void) {
    fault_regs_t r = {.cfsr = (1u << 7) | (1u << 15), .mmfar = 4u};
    fault_report_t rep;
    decode_fault(&r, &kFrame, &rep);
    check_eq((uintmax_t)rep.count, 0, __LINE__);
    check(rep.has_fault_address, __LINE__);
}

static void test_every_documented_bit(void) {
    fault_regs_t r = {.cfsr = 0x031F1F1Bu, .hfsr = 0x40000002u};
    fault_report_t rep;
    decode_fault(&r, &kFrame, &rep);
    check_eq((uintmax_t)rep.count, 17, __LINE__);
    if (!check(rep.count == 17, __LINE__)) return;
    check_str(rep.reasons[0], "FORCED", __LINE__);
    check_str(rep.reasons[1], "VECTTBL", __LINE__);
    check_str(rep.reasons[16], "DIVBYZERO", __LINE__);
}

int main(void) {
    run("null function pointer call", test_null_function_pointer_call);
    run("precise bus fault with address", test_precise_bus_fault_with_address);
    run("mmfar takes priority and order is fixed", test_mmfar_takes_priority_and_order_is_fixed);
    run("valid bits are not reasons", test_valid_bits_are_not_reasons);
    run("every documented bit", test_every_documented_bit);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. A table of {register selector, bit, name} in the order above, walked once, keeps the decoder
 *    short and the order right.
 *
 * 2. MMFAR takes priority: check cfsr & (1u << 7) first, then cfsr & (1u << 15).
 *
 * 3. thumb_bit_clear is (frame->xpsr & (1u << 24)) == 0. Combined with INVSTATE, it usually means
 *    a call through a function pointer whose value is even (or NULL).
 *
 * FOLLOW-UP QUESTIONS
 *   - How does the handler know whether the frame is on MSP or PSP? (Bit 2 of the EXC_RETURN
 *     value in LR on entry.)
 *   - Why can't you trust the stacked PC for an imprecise bus fault?
 *   - What do you save, where, so it survives a reset?
 */
