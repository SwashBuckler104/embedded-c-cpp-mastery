/*
 * Exercise 05 - core (20 min) - Compute a struct's layout like the compiler does
 *
 * Interviewers often ask for sizeof of a struct on a whiteboard. Turn that skill into code:
 * given each member's size and alignment, in declaration order, compute every offset, the
 * struct's alignment and its sizeof, using the standard ABI rules. The checks test your result
 * against real structs with offsetof and sizeof.
 *
 *     typedef struct { size_t size; size_t align; } member_t;   // align: power of two
 *     // Fills offsets[i]; stores the struct alignment in *struct_align; returns sizeof.
 *     // n >= 1.
 *     size_t layout_struct(const member_t *m, size_t n, size_t *offsets, size_t *struct_align);
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stdalign.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

typedef struct {
    size_t size;
    size_t align;
} member_t;

/* ===================== YOUR CODE ===================== */

size_t layout_struct(const member_t *m, size_t n, size_t *offsets, size_t *struct_align) {
    /* TODO: this ignores alignment entirely */
    size_t off = 0;
    for (size_t i = 0; i < n; i++) {
        offsets[i] = off;
        off += m[i].size;
    }
    *struct_align = 1;
    return off;
}

/* ============ CHECKS (no need to edit below) ============ */

static int failures = 0;

static int check_eq(uintmax_t got, uintmax_t want, int line) {
    if (got != want) {
        printf("      line %d: got %jd, expected %jd\n", line, (intmax_t)got, (intmax_t)want);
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

#define M(type) {sizeof(type), alignof(type)}

typedef struct { uint8_t a; uint32_t b; uint8_t c; uint16_t d; } s1_t;
typedef struct { uint8_t a; double b; uint8_t c; } s2_t;
typedef struct { uint16_t a[3]; uint64_t b; uint8_t c[5]; } s3_t;
typedef struct { s1_t inner; uint8_t x; void *p; } s4_t;

static void test_simple_struct(void) {
    const member_t m[] = {M(uint8_t), M(uint32_t), M(uint8_t), M(uint16_t)};
    size_t off[4];
    size_t al = 0;
    check_eq((uintmax_t)layout_struct(m, 4, off, &al), (uintmax_t)(sizeof(s1_t)), __LINE__);
    check_eq((uintmax_t)al, (uintmax_t)alignof(s1_t), __LINE__);
    check_eq((uintmax_t)off[1], (uintmax_t)offsetof(s1_t, b), __LINE__);
    check_eq((uintmax_t)off[2], (uintmax_t)offsetof(s1_t, c), __LINE__);
    check_eq((uintmax_t)off[3], (uintmax_t)offsetof(s1_t, d), __LINE__);
}

static void test_tail_padding(void) {
    const member_t m[] = {M(uint8_t), M(double), M(uint8_t)};
    size_t off[3];
    size_t al = 0;
    check_eq((uintmax_t)layout_struct(m, 3, off, &al), (uintmax_t)(sizeof(s2_t)), __LINE__);
    check_eq((uintmax_t)off[2], (uintmax_t)offsetof(s2_t, c), __LINE__);
}

static void test_arrays_and_nested(void) {
    const member_t m3[] = {{sizeof(uint16_t[3]), alignof(uint16_t)}, M(uint64_t),
                           {5, 1}};
    size_t off[3];
    size_t al = 0;
    check_eq((uintmax_t)layout_struct(m3, 3, off, &al), (uintmax_t)(sizeof(s3_t)), __LINE__);
    check_eq((uintmax_t)off[1], (uintmax_t)offsetof(s3_t, b), __LINE__);
    check_eq((uintmax_t)off[2], (uintmax_t)offsetof(s3_t, c), __LINE__);

    const member_t m4[] = {M(s1_t), M(uint8_t), M(void *)};
    check_eq((uintmax_t)layout_struct(m4, 3, off, &al), (uintmax_t)(sizeof(s4_t)), __LINE__);
    check_eq((uintmax_t)off[2], (uintmax_t)offsetof(s4_t, p), __LINE__);
    check_eq((uintmax_t)al, (uintmax_t)alignof(s4_t), __LINE__);
}

int main(void) {
    run("simple struct", test_simple_struct);
    run("tail padding", test_tail_padding);
    run("arrays and nested", test_arrays_and_nested);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Keep a running offset. Before placing member i, round offset up to m[i].align.
 *
 * 2. The struct's alignment is the maximum member alignment.
 *
 * 3. Finally, round the end offset up to the struct's alignment (tail padding).
 */
