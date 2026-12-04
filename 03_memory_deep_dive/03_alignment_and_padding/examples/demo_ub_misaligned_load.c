/*
 * demo_ub_misaligned_load.c - DELIBERATE undefined behaviour: a misaligned uint32_t load
 *
 * Dereferencing a uint32_t * that is not 4-byte aligned.
 *
 * UBSan reports:
 *   runtime error: load of misaligned address 0x... for type 'uint32_t',
 *   which requires 4 byte alignment
 * x86 executes it anyway (slower if it crosses a cache line). Cortex-M3/M4
 * executes a single LDR but faults on LDRD/LDM, which the compiler may use
 * when it assumes alignment. Cortex-M0 raises a HardFault on any unaligned
 * word or halfword access. Fix: memcpy (see unaligned_access.c).
 *
 * EMB-EXPECT(asan-ubsan): misaligned address
 *
 * Build and run (with the sanitizer that catches it):
 *   gcc -std=c17 -Wall -Wextra -g -O0 -fsanitize=address,undefined demo_ub_misaligned_load.c -o demo_ub_misaligned_load && ./demo_ub_misaligned_load
 */
#include <stdint.h>
#include <stdio.h>

int main(int argc, char **argv) {
    (void)argv;
    _Alignas(4) uint8_t buf[8] = {1, 2, 3, 4, 5, 6, 7, 8};
    const uint8_t *p = buf + argc; /* argc == 1: offset 1 */
    const uint32_t v = *(const uint32_t *)(const void *)p; /* UB: misaligned (and aliasing) */
    printf("read 0x%08X\n", (unsigned)v);
    return 0;
}
