/*
 * asm_tour.c - small functions whose generated code is worth reading. The
 * listings below are real: GCC 11 x86-64 (-O2) and arm-none-eabi-gcc 10
 * Cortex-M4 (-O2 -mthumb). See them yourself:
 *
 *   gcc -O2 -S -fno-asynchronous-unwind-tables asm_tour.c -o -
 *   arm-none-eabi-gcc -O2 -mcpu=cortex-m4 -mthumb -S asm_tour.c -o -
 *   objdump -d --no-show-raw-insn build/debug/exm_00_reading_assembly_asm_tour
 *
 * or paste the file into Compiler Explorer (godbolt.org).
 */
#include <stdint.h>

#include "emb_test.h"

typedef struct {
    uint16_t id;    /* offset 0 */
    uint8_t flags;  /* offset 2, then 1 byte of padding */
    int32_t value;  /* offset 4 */
} sample_t;

/* x86-64:  movl 4(%rdi), %eax ; ret        first argument arrives in rdi
 * M4:      ldr  r0, [r0, #4]  ; bx lr      first argument arrives in r0
 * The struct offset (4) is baked into the addressing mode. */
__attribute__((noinline)) static int32_t get_value(const sample_t *s) { return s->value; }

/* M4:  cbz r1, .L6              n == 0: skip the loop
 *      subs r3, r0, #4          p = v - 1 (pre-increment addressing below)
 *      add  r1, r3, r1, lsl #2  end = p + n * 4: scaling folded into the add
 *      movs r0, #0
 * .L5: ldr  r2, [r3, #4]!       load and advance p in one instruction
 *      cmp  r3, r1
 *      add  r0, r0, r2
 *      bne  .L5
 * The index i is gone: the compiler turned v[i] into a moving pointer. */
__attribute__((noinline)) static int32_t sum_i32(const int32_t *v, uint32_t n) {
    int32_t s = 0;
    for (uint32_t i = 0; i < n; i++) {
        s += v[i];
    }
    return s;
}

/* With a peripheral register (*(volatile uint32_t *)0x40011000) the M4 code is
 *      ldr r2, .L12             the address, from a literal pool after the function
 * .L9: ldr r3, [r2]             volatile: reloaded on every iteration
 *      lsls r3, r3, #26         shift bit 5 into the sign bit...
 *      bpl  .L9                 ...and branch while it's clear: a one-instruction bit test
 * Here a volatile global stands in for the register so the test can run. */
static volatile uint32_t g_status = 0x20u;

__attribute__((noinline)) static void wait_ready(void) {
    while ((g_status & 0x20u) == 0u) {
    }
}

/* AAPCS passes the first four integer arguments in r0-r3 and the fifth on
 * the stack: the M4 code for five() contains  ldr r0, [sp] .  SysV x86-64
 * has six argument registers (rdi, rsi, rdx, rcx, r8, r9), so e is in r8. */
__attribute__((noinline)) static int32_t five(int32_t a, int32_t b, int32_t c, int32_t d,
                                              int32_t e) {
    return a + b + c + d + e;
}

/* Without noinline, call_five() compiles to  movs r0, #30 : the whole call
 * was evaluated at compile time. */

TEST(behaviour_matches_the_listings) {
    sample_t s = {7, 0, -1234};
    CHECK_EQ(get_value(&s), -1234);
    const int32_t v[] = {1, 2, 3, 4};
    CHECK_EQ(sum_i32(v, 4), 10);
    CHECK_EQ(sum_i32(v, 0), 0);
    wait_ready(); /* bit 5 is already set: returns at once */
    CHECK_EQ(five(1, 2, 3, 4, 5), 15);
}
