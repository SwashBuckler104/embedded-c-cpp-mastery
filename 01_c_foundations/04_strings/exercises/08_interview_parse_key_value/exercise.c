/*
 * Exercise 08 - interview (25 min) - Parse a `key = value` configuration line in place
 *
 * A robot reads its parameters from a text file stored in flash, with lines like   max_speed =
 * 2.5   # m/s. Parse one line in place: no copies, no heap. Return pointers into the line for
 * the key and the value.
 *
 * Rules:
 *
 * - A # starts a comment that runs to the end of the line (no quoting support).
 * - Leading and trailing spaces and tabs are trimmed from both key and value. The value may be
 *   empty (name =) and may contain inner spaces (label = front left).
 * - A line that is empty, or only whitespace and/or a comment, is KV_BLANK.
 * - No = (after removing the comment) is KV_NO_EQUALS.
 * - The key must be non-empty and contain only [A-Za-z0-9_.], otherwise KV_BAD_KEY.
 * - key and value are written only on KV_OK.
 *
 *     typedef enum { KV_OK, KV_BLANK, KV_NO_EQUALS, KV_BAD_KEY } kv_status_t;
 *
 *     // Modifies line: writes '\0' to terminate the key and the value.
 *     kv_status_t parse_kv(char *line, char **key, char **value);
 *
 * RULES
 *   - No heap, no strtok, no sscanf. You may use strchr.
 *   - Only ' ' and '\t' count as whitespace (don't use isspace, which also accepts '\n', '\v' and
 *     others, and depends on the locale).
 *
 *   Expected complexity: O(n).
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef enum { KV_OK, KV_BLANK, KV_NO_EQUALS, KV_BAD_KEY } kv_status_t;

/* ===================== YOUR CODE ===================== */

kv_status_t parse_kv(char *line, char **key, char **value) {
    /* TODO */
    (void)line;
    (void)key;
    (void)value;
    return KV_BLANK;
}

/* ============ CHECKS (no need to edit below) ============ */

static int failures = 0;

static int check(int ok, int line) {
    if (!ok) {
        printf("      line %d: check failed\n", line);
        failures++;
    }
    return ok;
}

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

static void test_plain_and_trimmed(void) {
    char a[] = "rate=100";
    char *k = NULL, *v = NULL;
    check_eq((uintmax_t)parse_kv(a, &k, &v), (uintmax_t)KV_OK, __LINE__);
    check_str(k, "rate", __LINE__);
    check_str(v, "100", __LINE__);

    char b[] = " \t max_speed = 2.5   # m/s";
    check_eq((uintmax_t)parse_kv(b, &k, &v), (uintmax_t)KV_OK, __LINE__);
    check_str(k, "max_speed", __LINE__);
    check_str(v, "2.5", __LINE__);
}

static void test_value_with_spaces_and_empty_value(void) {
    char a[] = "label = front left  ";
    char *k = NULL, *v = NULL;
    check_eq((uintmax_t)parse_kv(a, &k, &v), (uintmax_t)KV_OK, __LINE__);
    check_str(v, "front left", __LINE__);

    char b[] = "imu.offset =";
    check_eq((uintmax_t)parse_kv(b, &k, &v), (uintmax_t)KV_OK, __LINE__);
    check_str(k, "imu.offset", __LINE__);
    check_str(v, "", __LINE__);
}

static void test_only_first_equals_splits(void) {
    char a[] = "expr = a=b";
    char *k = NULL, *v = NULL;
    check_eq((uintmax_t)parse_kv(a, &k, &v), (uintmax_t)KV_OK, __LINE__);
    check_str(k, "expr", __LINE__);
    check_str(v, "a=b", __LINE__);
}

static void test_blank_lines(void) {
    char *k = NULL, *v = NULL;
    char a[] = "";
    char b[] = "   \t ";
    char c[] = "# just a comment";
    char d[] = "   # indented comment = with equals";
    check_eq((uintmax_t)parse_kv(a, &k, &v), (uintmax_t)KV_BLANK, __LINE__);
    check_eq((uintmax_t)parse_kv(b, &k, &v), (uintmax_t)KV_BLANK, __LINE__);
    check_eq((uintmax_t)parse_kv(c, &k, &v), (uintmax_t)KV_BLANK, __LINE__);
    check_eq((uintmax_t)parse_kv(d, &k, &v), (uintmax_t)KV_BLANK, __LINE__);
    check(k == NULL && v == NULL, __LINE__);
}

static void test_errors(void) {
    char *k = NULL, *v = NULL;
    char a[] = "no equals here";
    char b[] = "value # = in comment only";
    char c[] = " = 5";
    char d[] = "bad key = 1";
    char e[] = "k-ey = 1";
    check_eq((uintmax_t)parse_kv(a, &k, &v), (uintmax_t)KV_NO_EQUALS, __LINE__);
    check_eq((uintmax_t)parse_kv(b, &k, &v), (uintmax_t)KV_NO_EQUALS, __LINE__);
    check_eq((uintmax_t)parse_kv(c, &k, &v), (uintmax_t)KV_BAD_KEY, __LINE__);
    check_eq((uintmax_t)parse_kv(d, &k, &v), (uintmax_t)KV_BAD_KEY, __LINE__);
    check_eq((uintmax_t)parse_kv(e, &k, &v), (uintmax_t)KV_BAD_KEY, __LINE__);
    check(k == NULL && v == NULL, __LINE__);
}

int main(void) {
    run("plain and trimmed", test_plain_and_trimmed);
    run("value with spaces and empty value", test_value_with_spaces_and_empty_value);
    run("only first equals splits", test_only_first_equals_splits);
    run("blank lines", test_blank_lines);
    run("errors", test_errors);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. First cut the comment: char *hash = strchr(line, '#'); if (hash) *hash = '\0';.
 *
 * 2. Write static char *trim(char *s): skip leading blanks, then walk back from the end over
 *    trailing blanks and write '\0' after the last non-blank. Return the new start.
 *
 * 3. Split at the first = by writing '\0' there. Trim both halves, then validate the key. Check
 *    for blank before looking for =.
 */
