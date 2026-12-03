/*
 * Solution 02 - Reverse a string in place
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* ===================== SOLUTION ===================== */

void str_reverse(char *s) {
    size_t len = strlen(s);
    if (len < 2) {
        return; /* also avoids forming s - 1 for "" */
    }
    char *lo = s;
    char *hi = s + len - 1;
    while (lo < hi) {
        char tmp = *lo;
        *lo++ = *hi;
        *hi-- = tmp;
    }
}

/* ============ CHECKS (same as exercise.c) ============ */

static int failures = 0;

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

static void test_odd_and_even_lengths(void) {
    char a[] = "abc";
    str_reverse(a);
    check_str(a, "cba", __LINE__);
    char b[] = "abcd";
    str_reverse(b);
    check_str(b, "dcba", __LINE__);
}

static void test_empty_and_single(void) {
    char e[] = "";
    str_reverse(e);
    check_str(e, "", __LINE__);
    char one[] = "x";
    str_reverse(one);
    check_str(one, "x", __LINE__);
}

static void test_only_up_to_terminator(void) {
    char s[16] = "ab";
    s[5] = 'Z'; /* bytes after the terminator must be untouched */
    str_reverse(s);
    check_str(s, "ba", __LINE__);
    check_eq((uintmax_t)s[5], 'Z', __LINE__);
}

static void test_reverse_twice_is_identity(void) {
    char s[] = "$GPGGA,123519,4807.038,N";
    str_reverse(s);
    check_str(s, "N,830.7084,915321,AGGPG$", __LINE__);
    str_reverse(s);
    check_str(s, "$GPGGA,123519,4807.038,N", __LINE__);
}

int main(void) {
    run("odd and even lengths", test_odd_and_even_lengths);
    run("empty and single", test_empty_and_single);
    run("only up to terminator", test_only_up_to_terminator);
    run("reverse twice is identity", test_reverse_twice_is_identity);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
