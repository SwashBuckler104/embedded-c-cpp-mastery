/*
 * Solution 08 - Parse a `key = value` configuration line in place
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef enum { KV_OK, KV_BLANK, KV_NO_EQUALS, KV_BAD_KEY } kv_status_t;

/* ===================== SOLUTION ===================== */

static bool is_blank(char c) { return c == ' ' || c == '\t'; }

static bool is_key_char(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
           c == '_' || c == '.';
}

/* Trim blanks on both sides in place; returns the new start. */
static char *trim(char *s) {
    while (is_blank(*s)) {
        s++;
    }
    char *end = s + strlen(s); /* one past the last character */
    while (end > s && is_blank(end[-1])) {
        end--;
    }
    *end = '\0';
    return s;
}

kv_status_t parse_kv(char *line, char **key, char **value) {
    char *hash = strchr(line, '#');
    if (hash != NULL) {
        *hash = '\0';
    }
    char *all = trim(line);
    if (*all == '\0') {
        return KV_BLANK;
    }
    char *eq = strchr(all, '=');
    if (eq == NULL) {
        return KV_NO_EQUALS;
    }
    *eq = '\0';
    char *k = trim(all);
    char *v = trim(eq + 1);
    if (*k == '\0') {
        return KV_BAD_KEY;
    }
    for (const char *p = k; *p != '\0'; p++) {
        if (!is_key_char(*p)) {
            return KV_BAD_KEY;
        }
    }
    *key = k;
    *value = v;
    return KV_OK;
}

/* ============ CHECKS (same as exercise.c) ============ */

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
