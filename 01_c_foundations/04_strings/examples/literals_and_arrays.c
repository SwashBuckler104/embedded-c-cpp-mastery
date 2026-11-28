/*
 * literals_and_arrays.c - a C string is a char array that ends at the first
 * '\0'. String literals are static, read-only arrays; a char array
 * initialised from a literal is your own writable copy.
 */
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "emb_test.h"

TEST(array_copy_vs_pointer_to_literal) {
    char name[] = "IMU";        /* 4-byte writable array: 'I' 'M' 'U' '\0' */
    const char *label = "IMU";  /* pointer to a static read-only literal */
    name[0] = 'i';              /* fine: our own copy */
    CHECK_STR(name, "iMU");
    CHECK_EQ(sizeof name, 4);
    CHECK_EQ(sizeof label, sizeof(void *));
    CHECK_EQ(strlen(label), 3);
    /* label[0] = 'i' would write to .rodata: undefined behaviour, and a
     * segfault on Linux (demo_ub_modify_literal.c). In C the literal's type is
     * char[4], not const char[4], so always point at literals with const char *. */
}

TEST(the_first_nul_ends_the_string) {
    const char packed[] = "ab\0cd"; /* 6 bytes: a b \0 c d \0 */
    CHECK_EQ(sizeof packed, 6);
    CHECK_EQ(strlen(packed), 2);
    CHECK_STR(packed + 3, "cd");
}

TEST(exact_size_array_has_no_terminator) {
    /* Legal C (an error in C++): exactly 3 chars, no room for '\0'. Useful for
     * fixed-width fields in wire formats, fatal if passed to strlen/printf("%s"). */
    const char tag[3] = "GGA";
    CHECK_EQ(sizeof tag, 3);
    CHECK_MEM(tag, "GGA", 3);
    char out[8];
    snprintf(out, sizeof out, "%.*s", (int)sizeof tag, tag); /* bounded: reads 3 chars */
    CHECK_STR(out, "GGA");
}

TEST(adjacent_literals_concatenate) {
    /* Done by the compiler: handy for long messages and for format macros. */
    const char *msg = "temp="
                      "21"
                      "C";
    CHECK_STR(msg, "temp=21C");
}

TEST(string_comparison_is_by_content) {
    char a[] = "GPS";
    const char *b = "GPS";
    CHECK((void *)a != (const void *)b); /* different objects */
    CHECK_EQ(strcmp(a, b), 0);           /* same contents */
    CHECK(strncmp("GPGGA", "GPRMC", 2) == 0);
    CHECK(strcmp("abc", "abd") < 0);
}
