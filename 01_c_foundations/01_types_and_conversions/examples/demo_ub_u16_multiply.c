/*
 * demo_ub_u16_multiply.c - DELIBERATE undefined behaviour.
 * Two uint16_t operands are promoted to (signed) int before multiplying.
 * 65535 * 65535 = 4294836225 does not fit in a 32-bit int, so the multiply
 * is a signed overflow, even though no signed variable appears in the code.
 *
 * Under -fsanitize=undefined this prints:
 *   runtime error: signed integer overflow: 65535 * 65535 cannot be represented in type 'int'
 * The fix is (uint32_t)a * b: the multiply is then done in unsigned int.
 *
 * EMB-EXPECT(asan-ubsan): signed integer overflow: 65535 \* 65535 cannot be represented in type 'int'
 */
#include <stdint.h>
#include <stdio.h>

int main(void) {
    volatile uint16_t a = 65535; /* volatile: stop constant folding */
    volatile uint16_t b = 65535;
    uint16_t x = a;
    uint16_t y = b;
    uint32_t product = (uint32_t)(x * y); /* UB: x * y is int * int */
    printf("product = %u\n", product);
    return 0;
}
