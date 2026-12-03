/*
 * Solution 07 - Quiz: structs, unions, enums and bit-fields
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== ANSWERS ===================== */

static const char *const answers[] = {
    "true",  /*  1: The order in which bit-fields are allocated within a storage unit is
                implementation-defined. */
    "false", /*  2: You can take the address of a bit-field member with &. */
    "true",  /*  3: A bit-field declared as plain int (no signed or unsigned) may be signed
                or unsigned, depending on the implementation. */
    "true",  /*  4: In C, enumeration constants have type int. */
    "false", /*  5: sizeof an enum type is always sizeof(int). */
    "false", /*  6: The size of a union is always exactly the size of its largest member. */
    "true",  /*  7: Assigning one struct to another copies arrays that are members of the
                struct. */
    "false", /*  8: Two structs of the same type can be compared with ==. */
    "false", /*  9: In C, reading a union member other than the one most recently written is
                always undefined behaviour. */
    "false", /* 10: A flexible array member adds to the sizeof of its struct. */
    "true",  /* 11: Members not named in a designated initialiser are zero-initialised. */
    "false", /* 12: Bit-fields are a portable way to describe a hardware register's layout. */
};

/* ============ CHECKS (same as exercise.c) ============ */

static const uint32_t answer_hashes[] = {
    0x4DB211E5u,
    0x0B069958u,
    0x4DB211E5u,
    0x4DB211E5u,
    0x0B069958u,
    0x0B069958u,
    0x4DB211E5u,
    0x0B069958u,
    0x0B069958u,
    0x0B069958u,
    0x4DB211E5u,
    0x0B069958u,
};

static int failures = 0;

/* Answers are compared by hash (FNV-1a of the lower-cased, trimmed text),
 * so this file does not give them away. */
static uint32_t answer_hash(const char *s) {
    uint32_t h = 2166136261u;
    int pending_space = 0;
    while (*s == ' ' || *s == '\t') {
        s++;
    }
    for (; *s != '\0'; s++) {
        if (*s == ' ' || *s == '\t') {
            pending_space = 1;
            continue;
        }
        if (pending_space) {
            h = (h ^ (uint32_t)' ') * 16777619u;
            pending_space = 0;
        }
        h = (h ^ (uint32_t)(unsigned char)tolower((unsigned char)*s)) * 16777619u;
    }
    return h;
}

static void check_answers(void) {
    const size_t n = sizeof answers / sizeof answers[0];
    for (size_t i = 0; i < n; i++) {
        const int ok = answer_hash(answers[i]) == answer_hashes[i];
        printf("%s  answer %zu: \"%s\"\n", ok ? "PASS" : "FAIL", i + 1, answers[i]);
        if (!ok) {
            failures++;
        }
    }
}

static void test_struct_union_quiz(void) { check_answers(); }

int main(void) {
    test_struct_union_quiz();

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
