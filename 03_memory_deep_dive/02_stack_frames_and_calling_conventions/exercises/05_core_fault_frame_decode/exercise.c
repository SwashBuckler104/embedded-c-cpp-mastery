/*
 * Exercise 05 - core (30-40 min) - Decode a Cortex-M fault: the stacked frame and the CFSR
 *
 * When a Cortex-M takes an exception, the hardware pushes a frame onto the stack that was in
 * use and puts a magic EXC_RETURN value in LR. A HardFault handler that decodes them can log
 * where the fault happened (the stacked PC) and why (the Configurable Fault Status Register),
 * which turns a dead board into a bug report.
 *
 *      frame (lowest address first):
 *        +0x00 r0
 *        +0x04 r1
 *        +0x08 r2
 *        +0x0C r3
 *        +0x10 r12
 *        +0x14 lr   (caller's return address)
 *        +0x18 pc   (the faulting instruction)
 *        +0x1C xPSR (bit 9 = 1: the hardware added 4 bytes of padding to align the frame to 8)
 *        basic frame 0x20 bytes, extended 0x68
 *
 *      EXC_RETURN (ARMv7-M):
 *        0xFFFFFFF1        return to Handler mode, MSP, basic frame
 *        0xFFFFFFF9        return to Thread mode,  MSP, basic frame
 *        0xFFFFFFFD        return to Thread mode,  PSP, basic frame
 *        0xFFFFFFE1/E9/ED  the same with an extended (FP) frame
 *        bit 2 = 1: PSP was in use; bit 3 = 1: Thread mode;
 *        bit 4 = 0: extended frame (adds s0-s15, FPSCR, reserved)
 *
 * The interrupted code's stack pointer was frame + frame size + (xPSR bit 9 ? 4 : 0).
 *
 *     typedef struct {
 *         uint32_t r0, r1, r2, r3, r12, lr, pc, xpsr;
 *         uint32_t frame_addr; // MSP or PSP, whichever EXC_RETURN says
 *         uint32_t sp_before;  // the interrupted code's SP
 *         bool used_psp, thread_mode, fp_frame;
 *     } fault_info_t;
 *
 *     // Decode using read32 to read target memory. False (out untouched) if exc_return isn't one
 *     // of the six values above.
 *     bool fault_decode(uint32_t exc_return, uint32_t msp, uint32_t psp,
 *                       uint32_t (*read32)(uint32_t addr), fault_info_t *out);
 *
 *     // The name of the lowest-numbered fault cause bit set in a CFSR value, or "NONE". The
 *     // address- valid flags MMARVALID (bit 7) and BFARVALID (bit 15) are not causes.
 *     const char *cfsr_cause(uint32_t cfsr);
 *
 *   Bit  Name         Bit  Name           Bit  Name
 *   0    IACCVIOL     8    IBUSERR        16   UNDEFINSTR
 *   1    DACCVIOL     9    PRECISERR      17   INVSTATE
 *   3    MUNSTKERR    10   IMPRECISERR    18   INVPC
 *   4    MSTKERR      11   UNSTKERR       19   NOCP
 *   5    MLSPERR      12   STKERR         24   UNALIGNED
 *                     13   LSPERR         25   DIVBYZERO
 *
 * On target, the handler is a few instructions of assembly that test bit 2 of LR, pass MSP or
 * PSP and LR to a C function like this one, and read32 is a plain pointer dereference.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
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
    uint32_t frame_addr;
    uint32_t sp_before;
    bool used_psp, thread_mode, fp_frame;
} fault_info_t;

/* ===================== YOUR CODE ===================== */

bool fault_decode(uint32_t exc_return, uint32_t msp, uint32_t psp,
                  uint32_t (*read32)(uint32_t addr), fault_info_t *out) {
    /* TODO: this assumes MSP and ignores EXC_RETURN */
    (void)exc_return;
    (void)psp;
    out->frame_addr = msp;
    out->pc = read32(msp);
    return true;
}

const char *cfsr_cause(uint32_t cfsr) {
    /* TODO */
    (void)cfsr;
    return "NONE";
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

/* 1 KiB of simulated target RAM at 0x20000000. */
#define RAM_BASE 0x20000000u
static uint32_t g_ram[256];
static uint32_t read32(uint32_t addr) {
    if (addr < RAM_BASE || addr - RAM_BASE >= sizeof g_ram || (addr & 3u) != 0u) {
        return 0xDEADBEEFu;
    }
    return g_ram[(addr - RAM_BASE) / 4u];
}
static void put_frame(uint32_t addr, const uint32_t w[8]) {
    memcpy(&g_ram[(addr - RAM_BASE) / 4u], w, 8 * sizeof(uint32_t));
}

static void test_task_fault_on_psp(void) {
    const uint32_t w[8] = {1, 2, 3, 4, 0xC, 0x08001235u, 0x08001240u, 0x21000000u};
    put_frame(0x20000100u, w);
    fault_info_t f;
    if (!check(fault_decode(0xFFFFFFFDu, 0x20000300u, 0x20000100u, read32, &f), __LINE__)) return;
    check(f.used_psp, __LINE__);
    check(f.thread_mode, __LINE__);
    check(!f.fp_frame, __LINE__);
    check_eq((uintmax_t)f.frame_addr, 0x20000100u, __LINE__);
    check_eq((uintmax_t)f.r0, 1u, __LINE__);
    check_eq((uintmax_t)f.r3, 4u, __LINE__);
    check_eq((uintmax_t)f.r12, 0xCu, __LINE__);
    check_eq((uintmax_t)f.lr, 0x08001235u, __LINE__);
    check_eq((uintmax_t)f.pc, 0x08001240u, __LINE__);
    check_eq((uintmax_t)f.xpsr, 0x21000000u, __LINE__);
    check_eq((uintmax_t)f.sp_before, 0x20000120u, __LINE__);
}

static void test_bare_metal_fault_on_msp_with_alignment_padding(void) {
    const uint32_t w[8] = {0, 0, 0, 0, 0, 0x080004A1u, 0x080004B6u, 0x01000200u};
    put_frame(0x20000200u, w);
    fault_info_t f;
    if (!check(fault_decode(0xFFFFFFF9u, 0x20000200u, 0x20000100u, read32, &f), __LINE__)) return;
    check(!f.used_psp, __LINE__);
    check(f.thread_mode, __LINE__);
    check_eq((uintmax_t)f.pc, 0x080004B6u, __LINE__);
    check_eq((uintmax_t)f.sp_before, 0x20000224u, __LINE__); /* 0x20 frame + 4 bytes of padding */
}

static void test_extended_frame_and_handler_mode(void) {
    const uint32_t w[8] = {9, 8, 7, 6, 5, 0x08002001u, 0x08002010u, 0x61000000u};
    put_frame(0x20000080u, w);
    fault_info_t f;
    if (!check(fault_decode(0xFFFFFFEDu, 0x20000300u, 0x20000080u, read32, &f), __LINE__)) return;
    check(f.fp_frame, __LINE__);
    check(f.used_psp, __LINE__);
    check_eq((uintmax_t)f.sp_before, 0x200000E8u, __LINE__); /* 0x68-byte extended frame */
    put_frame(0x20000300u, w);
    if (!check(fault_decode(0xFFFFFFF1u, 0x20000300u, 0x20000080u, read32, &f), __LINE__)) return;
    check(!f.thread_mode, __LINE__); /* a fault inside an interrupt handler */
    check(!f.used_psp, __LINE__);
    check(!f.fp_frame, __LINE__);
    check_eq((uintmax_t)f.r0, 9u, __LINE__);
    if (!check(fault_decode(0xFFFFFFE1u, 0x20000300u, 0x20000080u, read32, &f), __LINE__)) return;
    check(f.fp_frame && !f.thread_mode, __LINE__);
    if (!check(fault_decode(0xFFFFFFE9u, 0x20000300u, 0x20000080u, read32, &f), __LINE__)) return;
    check(f.fp_frame && f.thread_mode && !f.used_psp, __LINE__);
}

static void test_invalid_exc_return(void) {
    fault_info_t f;
    memset(&f, 0x5A, sizeof f);
    check(!fault_decode(0xFFFFFFF5u, 0x20000100u, 0x20000100u, read32, &f), __LINE__);
    check(!fault_decode(0x08001234u, 0x20000100u, 0x20000100u, read32, &f), __LINE__);
    check(!fault_decode(0xFFFFFF79u, 0x20000100u, 0x20000100u, read32, &f), __LINE__);
    check(!fault_decode(0xFFFFFFFFu, 0x20000100u, 0x20000100u, read32, &f), __LINE__);
    check_eq((uintmax_t)f.pc, 0x5A5A5A5Au, __LINE__);
}

static void test_cfsr_causes(void) {
    /* jumped to an address without bit 0 */
    check_str(cfsr_cause(0x00020000u), "INVSTATE", __LINE__);
    check_str(cfsr_cause(0x00008200u), "PRECISERR", __LINE__);    /* BFARVALID is not a cause */
    check_str(cfsr_cause(0x00000082u), "DACCVIOL", __LINE__);     /* MMARVALID is not a cause */
    check_str(cfsr_cause(0x02000000u), "DIVBYZERO", __LINE__);
    check_str(cfsr_cause(0x01000000u), "UNALIGNED", __LINE__);
    check_str(cfsr_cause(0x00080000u), "NOCP", __LINE__);         /* FPU not enabled */
    /* stack overflow while stacking */
    check_str(cfsr_cause(0x00001000u), "STKERR", __LINE__);
    check_str(cfsr_cause(0x00000010u), "MSTKERR", __LINE__);
    check_str(cfsr_cause(0x00000080u), "NONE", __LINE__);
    check_str(cfsr_cause(0u), "NONE", __LINE__);
    check_str(cfsr_cause(0x00010001u), "IACCVIOL", __LINE__);     /* lowest bit wins */
}

int main(void) {
    run("task fault on psp", test_task_fault_on_psp);
    run("bare metal fault on msp with alignment padding",
        test_bare_metal_fault_on_msp_with_alignment_padding);
    run("extended frame and handler mode", test_extended_frame_and_handler_mode);
    run("invalid exc return", test_invalid_exc_return);
    run("cfsr causes", test_cfsr_causes);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Validate EXC_RETURN first: compare against the six legal values, or check that bits 31-5 are
 *    all ones apart from bit 4 and that the low nibble is 1, 9 or D.
 *
 * 2. Thread mode with MSP (0xFFFFFFF9) is normal on a bare-metal system without an RTOS. With an
 *    RTOS, tasks run on PSP, and a fault in a task gives 0xFFFFFFFD.
 *
 * 3. A stacking fault (MSTKERR, STKERR) means the frame itself couldn't be pushed, usually a stack
 *    overflow, and the frame contents can't be trusted.
 */
