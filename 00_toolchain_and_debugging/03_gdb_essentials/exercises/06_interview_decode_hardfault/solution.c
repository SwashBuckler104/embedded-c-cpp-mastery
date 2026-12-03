/*
 * Solution 06 - Decode a Cortex-M HardFault
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -O0 solution.c -o solution && ./solution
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

/* ===================== SOLUTION ===================== */

enum { REG_HFSR, REG_CFSR };

static const struct {
    uint8_t reg;
    uint8_t bit;
    const char *name;
} kBits[] = {
    {REG_HFSR, 30, "FORCED"},     {REG_HFSR, 1, "VECTTBL"},      {REG_CFSR, 0, "IACCVIOL"},
    {REG_CFSR, 1, "DACCVIOL"},    {REG_CFSR, 3, "MUNSTKERR"},    {REG_CFSR, 4, "MSTKERR"},
    {REG_CFSR, 8, "IBUSERR"},     {REG_CFSR, 9, "PRECISERR"},    {REG_CFSR, 10, "IMPRECISERR"},
    {REG_CFSR, 11, "UNSTKERR"},   {REG_CFSR, 12, "STKERR"},      {REG_CFSR, 16, "UNDEFINSTR"},
    {REG_CFSR, 17, "INVSTATE"},   {REG_CFSR, 18, "INVPC"},       {REG_CFSR, 19, "NOCP"},
    {REG_CFSR, 24, "UNALIGNED"},  {REG_CFSR, 25, "DIVBYZERO"},
};

#define CFSR_MMARVALID (1u << 7)
#define CFSR_BFARVALID (1u << 15)
#define XPSR_T (1u << 24)

void decode_fault(const fault_regs_t *regs, const exc_frame_t *frame, fault_report_t *out) {
    memset(out, 0, sizeof *out);
    for (size_t i = 0; i < sizeof kBits / sizeof kBits[0]; i++) {
        uint32_t value = kBits[i].reg == REG_HFSR ? regs->hfsr : regs->cfsr;
        if ((value & (1u << kBits[i].bit)) != 0u && out->count < FAULT_MAX_REASONS) {
            out->reasons[out->count++] = kBits[i].name;
        }
    }
    if (regs->cfsr & CFSR_MMARVALID) {
        out->has_fault_address = true;
        out->fault_address = regs->mmfar;
    } else if (regs->cfsr & CFSR_BFARVALID) {
        out->has_fault_address = true;
        out->fault_address = regs->bfar;
    }
    out->pc = frame->pc;
    out->lr = frame->lr;
    out->thumb_bit_clear = (frame->xpsr & XPSR_T) == 0u;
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
