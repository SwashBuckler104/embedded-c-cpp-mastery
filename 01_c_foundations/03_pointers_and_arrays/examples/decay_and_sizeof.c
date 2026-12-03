/*
 * decay_and_sizeof.c - an array is NOT a pointer, but it turns into one
 *
 * An array is a block of elements sitting next to each other in memory.
 * In almost every expression, the array's name is converted ("decays") into
 * a pointer to its first element, and the length is lost. Only three places
 * keep the real array: sizeof, & (address-of), and a string literal used to
 * initialise a char array.
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g decay_and_sizeof.c -o decay_and_sizeof && ./decay_and_sizeof
 *
 * Expected warning: -Wsizeof-array-argument
 *   The compiler warns about param_size() below. That warning is the compiler
 *   catching a real bug, which is exactly what this example wants you to see.
 *
 * The output assumes a 64-bit PC, where a pointer is 8 bytes.
 * (On a 32-bit Cortex-M it would be 4.)
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

/* Number of elements in a REAL array. Gives garbage if you pass it a pointer. */
#define ARRAY_LEN(a) (sizeof(a) / sizeof((a)[0]))

/* The [16] here does nothing: the compiler treats the parameter as
 * "const uint16_t *samples". So sizeof gives the size of a pointer, not 32. */
static size_t param_size(const uint16_t samples[16]) {
    return sizeof samples;
}

/* The correct way: pass a pointer AND a length. */
static uint32_t sum_u16(const uint16_t *samples, size_t count) {
    uint32_t total = 0;
    for (size_t i = 0; i < count; i++) {
        total += samples[i];
    }
    return total;
}

int main(void) {
    printf("--- 1. sizeof: array vs pointer ---\n");
    uint16_t adc[16] = {0}; /* 16 elements x 2 bytes = 32 bytes */
    uint16_t *p = adc;      /* adc decays to &adc[0] */

    printf("sizeof adc         = %zu   (whole array: 16 x 2 bytes)\n", sizeof adc);
    printf("sizeof p           = %zu    (just an address)\n", sizeof p);
    printf("param_size(adc)    = %zu    (inside a function the array is a pointer!)\n",
           param_size(adc));
    printf("ARRAY_LEN(adc)     = %zu\n", ARRAY_LEN(adc));

    printf("\n--- 2. adc and &adc: same address, different type ---\n");
    uint16_t *first = adc;        /* type: pointer to one uint16_t  */
    uint16_t (*whole)[16] = &adc; /* type: pointer to the whole array */
    printf("same address?      %s\n", (void *)first == (void *)whole ? "yes" : "no");
    printf("first + 1 moves    %u bytes   (one uint16_t)\n",
           (unsigned)((uintptr_t)(first + 1) - (uintptr_t)first));
    printf("whole + 1 moves    %u bytes  (the whole 16-element array)\n",
           (unsigned)((uintptr_t)(whole + 1) - (uintptr_t)whole));

    printf("\n--- 3. char array vs pointer to a string literal ---\n");
    char buf[] = "UART";      /* your own 5-byte copy: 'U','A','R','T','\0' */
    const char *lit = "UART"; /* points at read-only memory (flash on an MCU) */
    printf("sizeof buf         = %zu    (4 letters + the '\\0' terminator)\n", sizeof buf);
    printf("sizeof lit         = %zu    (just a pointer)\n", sizeof lit);
    buf[0] = 'u'; /* fine: buf is a writable array. lit[0] = 'u' would be UB. */
    printf("after buf[0]='u'   buf = \"%s\"\n", buf);

    printf("\n--- 4. Always pass the length explicitly ---\n");
    const uint16_t samples[] = {100, 200, 300, 400};
    printf("sum_u16(samples, %zu) = %u\n", ARRAY_LEN(samples),
           (unsigned)sum_u16(samples, ARRAY_LEN(samples)));
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. sizeof: array vs pointer ---
 *   sizeof adc         = 32   (whole array: 16 x 2 bytes)
 *   sizeof p           = 8    (just an address)
 *   param_size(adc)    = 8    (inside a function the array is a pointer!)
 *   ARRAY_LEN(adc)     = 16
 *
 *   --- 2. adc and &adc: same address, different type ---
 *   same address?      yes
 *   first + 1 moves    2 bytes   (one uint16_t)
 *   whole + 1 moves    32 bytes  (the whole 16-element array)
 *
 *   --- 3. char array vs pointer to a string literal ---
 *   sizeof buf         = 5    (4 letters + the '\0' terminator)
 *   sizeof lit         = 8    (just a pointer)
 *   after buf[0]='u'   buf = "uART"
 *
 *   --- 4. Always pass the length explicitly ---
 *   sum_u16(samples, 4) = 1000
 */
