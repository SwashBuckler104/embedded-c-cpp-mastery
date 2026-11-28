/*
 * decay_and_sizeof.c - an array is a block of objects; most expressions turn
 * its name into a pointer to the first element ("decay"). sizeof, & and
 * string-literal initialisers are the exceptions.
 *
 * Assumes an LP64 host (x86-64/AArch64 Linux): pointers are 8 bytes.
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "emb_test.h"

#define ARRAY_LEN(a) (sizeof(a) / sizeof((a)[0]))

/* The [16] is documentation only: the parameter's type is uint16_t *.
 * GCC and Clang both flag this with -Wsizeof-array-argument (on by default),
 * which -Werror turns into a build failure. We silence it here only to show
 * what the expression evaluates to. */
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wsizeof-array-argument"
static size_t param_size(const uint16_t samples[16]) {
    return sizeof samples; /* size of a pointer, NOT 32 */
}
#pragma GCC diagnostic pop

/* The honest signature: pointer plus length. */
static uint32_t sum_u16(const uint16_t *samples, size_t count) {
    uint32_t total = 0;
    for (size_t i = 0; i < count; i++) {
        total += samples[i];
    }
    return total;
}

TEST(sizeof_array_vs_pointer) {
    uint16_t adc[16] = {0};
    uint16_t *p = adc; /* decay: &adc[0] */

    printf("sizeof adc     = %zu  (16 elements * 2 bytes)\n", sizeof adc);
    printf("sizeof p       = %zu  (just a pointer)\n", sizeof p);
    printf("sizeof param   = %zu  (array parameter is really a pointer)\n", param_size(adc));
    printf("ARRAY_LEN(adc) = %zu\n", ARRAY_LEN(adc));

    CHECK_EQ(sizeof adc, 32);
    CHECK_EQ(sizeof p, sizeof(void *));
    CHECK_EQ(param_size(adc), sizeof(void *));
    CHECK_EQ(ARRAY_LEN(adc), 16);
}

TEST(address_of_array_is_a_different_type) {
    uint16_t adc[16] = {0};
    uint16_t *first = adc;          /* type: uint16_t *        */
    uint16_t (*whole)[16] = &adc;   /* type: uint16_t (*)[16]  */

    /* Same address, different types, so +1 moves a different distance. */
    CHECK_EQ_PTR((void *)first, (void *)whole);
    CHECK_EQ((uintptr_t)(first + 1) - (uintptr_t)first, 2);
    CHECK_EQ((uintptr_t)(whole + 1) - (uintptr_t)whole, 32);
}

TEST(string_literal_vs_pointer) {
    char buf[] = "UART";        /* array of 5 chars, copied onto the stack */
    const char *lit = "UART";   /* pointer to a literal in .rodata */

    CHECK_EQ(sizeof buf, 5);    /* includes the NUL */
    CHECK_EQ(sizeof lit, sizeof(char *));
    buf[0] = 'u';               /* fine: buf is our own writable array */
    CHECK_STR(buf, "uART");
}

TEST(pass_length_explicitly) {
    const uint16_t samples[] = {100, 200, 300, 400};
    CHECK_EQ(sum_u16(samples, ARRAY_LEN(samples)), 1000);
    CHECK_EQ(sum_u16(samples, 0), 0);
}
