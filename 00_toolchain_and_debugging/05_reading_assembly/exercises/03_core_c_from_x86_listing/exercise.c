/*
 * Exercise 03 - core (25-35 min) - Write the C for an x86-64 listing
 *
 * You've been handed a binary with no source: only the disassembly of two functions, compiled
 * by GCC 11 for x86-64 at -O2. Work out what they compute, and write C that behaves
 * identically. The checks compare your functions against the original's outputs for dozens of
 * inputs.
 *
 *     mystery_a:                       # x in edi, result in eax
 *             subl    $1, %edi
 *             movl    %edi, %eax
 *             shrl    %eax             # shift right by 1
 *             orl     %edi, %eax
 *             movl    %eax, %edi
 *             shrl    $2, %edi
 *             orl     %eax, %edi
 *             movl    %edi, %eax
 *             shrl    $4, %eax
 *             orl     %edi, %eax
 *             movl    %eax, %edx
 *             shrl    $8, %edx
 *             orl     %eax, %edx
 *             movl    %edx, %eax
 *             shrl    $16, %eax
 *             orl     %edx, %eax
 *             addl    $1, %eax
 *             ret
 *
 *     mystery_b:                       # v in rdi, n in rsi, limit in dx (16-bit)
 *             testq   %rsi, %rsi
 *             je      .L8
 *             leaq    (%rdi,%rsi,2), %rsi
 *             xorl    %r8d, %r8d
 *     .L7:
 *             movzwl  (%rdi), %ecx
 *             movl    %ecx, %eax
 *             negw    %ax
 *             cmovs   %ecx, %eax       # if the negation is negative, keep the original
 *             cmpw    %dx, %ax
 *             setg    %al              # signed greater-than, as 0 or 1
 *             addq    $2, %rdi
 *             movzbl  %al, %eax
 *             addq    %rax, %r8
 *             cmpq    %rsi, %rdi
 *             jne     .L7
 *             movq    %r8, %rax
 *             ret
 *     .L8:
 *             xorl    %r8d, %r8d
 *             movq    %r8, %rax
 *             ret
 *
 * The checks never pass -32768 in v (look at what the listing does with it, and why the C
 * version needs care there too).
 *
 * Expected complexity: O(1) and O(n).
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== YOUR CODE ===================== */

uint32_t mystery_a(uint32_t x) {
    /* TODO: read the listing */
    return x;
}

size_t mystery_b(const int16_t *v, size_t n, int16_t limit) {
    /* TODO: read the listing */
    (void)v;
    (void)limit;
    return n;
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

static const uint32_t kA_in[] = {
    0x00000000u, 0x00000001u, 0x00000002u, 0x00000003u, 0x00000004u, 0x00000005u, 0x00000007u,
    0x00000008u, 0x00000009u, 0x000003E8u, 0x000003FFu, 0x00000400u, 0x00000401u, 0x7FFFFFFFu,
    0x80000000u, 0x80000001u, 0xFFFFFFFFu, 0x269E0D37u, 0xA6A3A450u, 0x892F902Bu, 0x81E74EF5u,
    0x099950D8u, 0x6F03675Au, 0x11E20B8Fu, 0x6CAD4A26u, 0xF29D0DA9u, 0x658CDA14u, 0xF9EBDACCu,
    0xDBC496CBu, 0x4A23D596u, 0x2E44158Bu, 0xA38FD547u, 0x5F557203u, 0x34B9B5DFu, 0x506BF2EFu,
    0x7403E430u, 0x4CBD87ADu,
};
static const uint32_t kA_out[] = {
    0x00000000u, 0x00000001u, 0x00000002u, 0x00000004u, 0x00000004u, 0x00000008u, 0x00000008u,
    0x00000008u, 0x00000010u, 0x00000400u, 0x00000400u, 0x00000400u, 0x00000800u, 0x80000000u,
    0x80000000u, 0x00000000u, 0x00000000u, 0x40000000u, 0x00000000u, 0x00000000u, 0x00000000u,
    0x10000000u, 0x80000000u, 0x20000000u, 0x80000000u, 0x00000000u, 0x80000000u, 0x00000000u,
    0x00000000u, 0x80000000u, 0x40000000u, 0x00000000u, 0x80000000u, 0x40000000u, 0x80000000u,
    0x80000000u, 0x80000000u,
};

static void test_mystery_a_matches_the_listing(void) {
    for (size_t i = 0; i < sizeof kA_in / sizeof kA_in[0]; i++) {
        check_eq((uintmax_t)mystery_a(kA_in[i]), (uintmax_t)kA_out[i], __LINE__);
    }
}

static const int16_t kB1[] = {100, -100, 101, -101};
static const int16_t kB2[] = {0, 0, 0};
static const int16_t kB3[] = {32767, -32767, 5, -5};
static const int16_t kB4[] = {
    19293, -20986, 13042, 18339, -16770, -27403, 4878, -13090, 1652, -320, 24586, -10257, 15037,
    -3353, -13897, 7141, 31469, -27970, -25030, 783, -5365, -21957, 16852, -10351, -22807, 28395,
    -723, -5131, -30198, 30279, 11025, -27681, 17339, 3807, 4786, 18947, 24608, 20864, -12206,
    -10477,
};
static const int16_t kB5[] = {
    58, 208, 293, 167, -230, -205, -24, 185, -234, -238, 17, 291, 156, -9, 95, 55, -277, 172, 63,
    -128, -181, 205, -240, -77, -6,
};

static void test_mystery_b_matches_the_listing(void) {
    check_eq((uintmax_t)mystery_b(NULL, 0, 100), 0, __LINE__);
    check_eq((uintmax_t)mystery_b(kB1, 4, 100), 2, __LINE__);
    check_eq((uintmax_t)mystery_b(kB2, 3, -1), 3, __LINE__);
    check_eq((uintmax_t)mystery_b(kB3, 4, 5), 2, __LINE__);
    check_eq((uintmax_t)mystery_b(kB4, 40, 1000), 37, __LINE__);
    check_eq((uintmax_t)mystery_b(kB5, 25, 0), 25, __LINE__);
}

int main(void) {
    run("mystery a matches the listing", test_mystery_a_matches_the_listing);
    run("mystery b matches the listing", test_mystery_b_matches_the_listing);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. mystery_a: after subtracting 1, each x |= x >> k step copies the highest set bit into every
 *    lower position. Adding 1 then gives a power of two. Try x = 5 by hand.
 *
 * 2. mystery_b: negw plus cmovs is a branch-free absolute value of a 16-bit number. setg turns a
 *    signed comparison into 0 or 1, which is added to a counter in r8.
 *
 * 3. Compile your answer with gcc -O2 -S -fno-asynchronous-unwind-tables -fcf-protection=none and
 *    compare. You'll probably get the same instructions.
 */
