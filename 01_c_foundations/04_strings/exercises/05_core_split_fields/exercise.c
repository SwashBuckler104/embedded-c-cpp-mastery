/*
 * Exercise 05 - core (20-30 min) - Split a sentence into fields, in place
 *
 * GNSS receivers send comma-separated NMEA sentences such as
 * GPGGA,123519,4807.038,N,01131.000,E,1,08,0.9,545.4,M,,M,,. Empty fields are meaningful: an
 * empty field means "no data". strtok is the wrong tool for this. It merges consecutive
 * separators, so empty fields vanish and every later field shifts position. It also keeps
 * hidden static state, so it isn't reentrant (two tasks parsing at once corrupt each other).
 *
 * Write a reentrant splitter that replaces each separator with '\0' and records a pointer to
 * the start of each field.
 *
 *     // Split line in place at every sep. Stores up to max field pointers in
 *     // fields[] and returns the total number of fields found (which may exceed max:
 *     // extra fields are counted but not stored). An empty line has one empty field.
 *     size_t split_fields(char *line, char sep, char *fields[], size_t max);
 *
 * RULES
 *   - No strtok, strtok_r or strsep, and no heap.
 *   - Keep empty fields, including a trailing one after a final separator.
 *   - If there are more than max fields, the stored ones are still NUL-terminated, the rest of
 *     the line is still split, and the return value is the full count, so the caller can detect
 *     overflow.
 *
 *   Expected complexity: O(n) time, O(1) extra space.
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
#include <string.h>

/* ===================== YOUR CODE ===================== */

size_t split_fields(char *line, char sep, char *fields[], size_t max) {
    /* TODO */
    (void)line;
    (void)sep;
    (void)fields;
    (void)max;
    return 0;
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

static void test_simple_fields(void) {
    char line[] = "a,bb,ccc";
    char *f[8];
    check_eq((uintmax_t)split_fields(line, ',', f, 8), 3, __LINE__);
    check_str(f[0], "a", __LINE__);
    check_str(f[1], "bb", __LINE__);
    check_str(f[2], "ccc", __LINE__);
}

static void test_empty_fields_are_kept(void) {
    char line[] = "GPGGA,123519,,N,,";
    char *f[8];
    check_eq((uintmax_t)split_fields(line, ',', f, 8), 6, __LINE__);
    check_str(f[0], "GPGGA", __LINE__);
    check_str(f[1], "123519", __LINE__);
    check_str(f[2], "", __LINE__);
    check_str(f[3], "N", __LINE__);
    check_str(f[4], "", __LINE__);
    check_str(f[5], "", __LINE__); /* after the trailing comma */
}

static void test_empty_line_has_one_empty_field(void) {
    char line[] = "";
    char *f[2] = {NULL, NULL};
    check_eq((uintmax_t)split_fields(line, ',', f, 2), 1, __LINE__);
    check_str(f[0], "", __LINE__);
}

static void test_only_separators(void) {
    char line[] = ",,";
    char *f[4];
    check_eq((uintmax_t)split_fields(line, ',', f, 4), 3, __LINE__);
    check_str(f[0], "", __LINE__);
    check_str(f[1], "", __LINE__);
    check_str(f[2], "", __LINE__);
}

static void test_more_fields_than_slots(void) {
    char line[] = "1;2;3;4;5";
    char *f[2];
    check_eq((uintmax_t)split_fields(line, ';', f, 2), 5, __LINE__);
    check_str(f[0], "1", __LINE__); /* still terminated: the line was split fully */
    check_str(f[1], "2", __LINE__);
}

static void test_zero_slots_just_counts(void) {
    char line[] = "x|y|z";
    check_eq((uintmax_t)split_fields(line, '|', NULL, 0), 3, __LINE__);
}

static void test_reentrant_two_lines_interleaved(void) {
    char a[] = "a1,a2";
    char b[] = "b1,b2,b3";
    char *fa[4], *fb[4];
    check_eq((uintmax_t)split_fields(a, ',', fa, 4), 2, __LINE__);
    check_eq((uintmax_t)split_fields(b, ',', fb, 4), 3, __LINE__);
    check_str(fa[1], "a2", __LINE__); /* parsing b didn't disturb a's results */
    check_str(fb[2], "b3", __LINE__);
}

int main(void) {
    run("simple fields", test_simple_fields);
    run("empty fields are kept", test_empty_fields_are_kept);
    run("empty line has one empty field", test_empty_line_has_one_empty_field);
    run("only separators", test_only_separators);
    run("more fields than slots", test_more_fields_than_slots);
    run("zero slots just counts", test_zero_slots_just_counts);
    run("reentrant two lines interleaved", test_reentrant_two_lines_interleaved);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. The first field always starts at line. Every separator ends one field and starts the next at
 *    the following character.
 *
 * 2. Keep a count. Store fields[count] only if count < max, but increment count either way.
 *
 * 3. Loop over char *p = line; *p != '\0'; p++. When *p == sep, write '\0', then record p + 1 as
 *    the next field's start.
 */
