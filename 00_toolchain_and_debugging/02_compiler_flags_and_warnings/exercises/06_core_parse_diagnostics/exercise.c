/*
 * Exercise 06 - core (30-40 min) - Parse compiler diagnostics for a CI warning report
 *
 * A CI job collects the build log and reports how many warnings of each kind appeared, so a new
 * warning class is visible even before -Werror is switched on for legacy code. GCC and Clang
 * print one diagnostic per line in nearly the same format:
 *
 *     src/imu.c:42:17: warning: conversion from 'int' to 'uint8_t' may change value [-Wconversion]
 *     src/imu.c:42:17: error: conversion from 'int' to 'uint8_t' may ... [-Werror=conversion]
 *     src/uart.c:7:13: error: unused function 'crc' [-Werror,-Wunused-function]
 *     src/main.c:3:10: fatal error: board.h: No such file or directory
 *     src/main.c:9:5: note: in expansion of macro 'CHECK'
 *     C:/work/fw/src/a.c:1:2: warning: missing braces [-Wmissing-braces]
 *
 *     typedef enum { DIAG_NOTE, DIAG_WARNING, DIAG_ERROR, DIAG_FATAL } diag_kind_t;
 *     typedef struct {
 *         char file[128];
 *         unsigned line, col;
 *         diag_kind_t kind;
 *         char flag[64];           // normalised "-Wconversion", or "" if none
 *         const char *message;     // points into the input line
 *         size_t message_len;      // without the trailing " [flag]"
 *     } diag_t;
 *
 *     bool parse_diagnostic(const char *line, diag_t *out);   // false if not a diagnostic line
 *
 * RULES
 *   - The file name ends at the first :<digits>:<digits>:  sequence (so C:/work/... and paths
 *     with colons still work). It must fit in file with its terminator, or the line is rejected.
 *   - Kinds are note, warning, error and fatal error.
 *   - A trailing [...] is the flag. Normalise -Werror=conversion and -Werror,-Wunused-function to
 *     -Wconversion and -Wunused-function. A bracket that doesn't start with -W (Clang's
 *     [clang-diagnostic-...] from tidy, for example) is not a flag: leave it in the message.
 *   - The message excludes the flag bracket and the space before it.
 *   - Lines that don't match (In file included from..., make: *** ..., blank lines) give false, and
 *     *out is left untouched.
 *
 *   Expected complexity: O(line length).
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <ctype.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum { DIAG_NOTE, DIAG_WARNING, DIAG_ERROR, DIAG_FATAL } diag_kind_t;
typedef struct {
    char file[128];
    unsigned line, col;
    diag_kind_t kind;
    char flag[64];
    const char *message;
    size_t message_len;
} diag_t;

/* ===================== YOUR CODE ===================== */

bool parse_diagnostic(const char *line, diag_t *out) {
    /* TODO */
    (void)line;
    (void)out;
    return false;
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

static void check_message(const diag_t *d, const char *expected) {
    check_eq((uintmax_t)d->message_len, (uintmax_t)strlen(expected), __LINE__);
    check(d->message != NULL && strncmp(d->message, expected, d->message_len) == 0, __LINE__);
}

static void test_gcc_warning(void) {
    diag_t d;
    const char *in =
        "src/imu.c:42:17: warning: conversion from 'int' to 'uint8_t' may change value"
        " [-Wconversion]";
    if (!check(parse_diagnostic(in, &d), __LINE__)) return;
    check_str(d.file, "src/imu.c", __LINE__);
    check_eq((uintmax_t)d.line, 42, __LINE__);
    check_eq((uintmax_t)d.col, 17, __LINE__);
    check_eq((uintmax_t)d.kind, (uintmax_t)DIAG_WARNING, __LINE__);
    check_str(d.flag, "-Wconversion", __LINE__);
    check_message(&d, "conversion from 'int' to 'uint8_t' may change value");
}

static void test_werror_spellings_are_normalised(void) {
    diag_t d;
    const char *in = "a.c:1:2: error: x [-Werror=sign-compare]";
    if (!check(parse_diagnostic(in, &d), __LINE__)) return;
    check_eq((uintmax_t)d.kind, (uintmax_t)DIAG_ERROR, __LINE__);
    check_str(d.flag, "-Wsign-compare", __LINE__);
    check_message(&d, "x");
    in = "src/uart.c:7:13: error: unused function 'crc' [-Werror,-Wunused-function]\n";
    if (!check(parse_diagnostic(in, &d), __LINE__)) return;
    check_str(d.flag, "-Wunused-function", __LINE__);
    check_message(&d, "unused function 'crc'");
}

static void test_no_flag_fatal_and_note(void) {
    diag_t d;
    const char *in = "src/main.c:3:10: fatal error: board.h: No such file or directory";
    if (!check(parse_diagnostic(in, &d), __LINE__)) return;
    check_eq((uintmax_t)d.kind, (uintmax_t)DIAG_FATAL, __LINE__);
    check_str(d.flag, "", __LINE__);
    check_message(&d, "board.h: No such file or directory");
    in = "src/main.c:9:5: note: in expansion of macro 'CHECK'";
    if (!check(parse_diagnostic(in, &d), __LINE__)) return;
    check_eq((uintmax_t)d.kind, (uintmax_t)DIAG_NOTE, __LINE__);
}

static void test_colons_in_paths_and_non_flag_brackets(void) {
    diag_t d;
    const char *in = "C:/work/fw/src/a.c:1:2: warning: missing braces [-Wmissing-braces]";
    if (!check(parse_diagnostic(in, &d), __LINE__)) return;
    check_str(d.file, "C:/work/fw/src/a.c", __LINE__);
    check_eq((uintmax_t)d.line, 1, __LINE__);
    in = "x.c:5:1: warning: index [i] out of range";
    if (!check(parse_diagnostic(in, &d), __LINE__)) return;
    check_str(d.flag, "", __LINE__);
    check_message(&d, "index [i] out of range");
    in = "x.c:5:1: warning: bad thing [clang-diagnostic-foo]";
    if (!check(parse_diagnostic(in, &d), __LINE__)) return;
    check_str(d.flag, "", __LINE__);
    check_message(&d, "bad thing [clang-diagnostic-foo]");
}

static void test_non_diagnostic_lines_rejected(void) {
    diag_t d = {.line = 777};
    check(!parse_diagnostic("In file included from src/main.c:1:", &d), __LINE__);
    check(!parse_diagnostic("make: *** [Makefile:12: all] Error 1", &d), __LINE__);
    check(!parse_diagnostic("", &d), __LINE__);
    check(!parse_diagnostic("a.c:1:2: remark: whatever", &d), __LINE__);
    check(!parse_diagnostic("a.c:x:2: warning: y", &d), __LINE__);
    check_eq((uintmax_t)d.line, 777, __LINE__);
}

static void test_file_name_too_long_rejected(void) {
    char line[400];
    memset(line, 'p', 200);
    strcpy(line + 200, ".c:1:1: warning: w [-Wall]");
    diag_t d;
    check(!parse_diagnostic(line, &d), __LINE__);
}

int main(void) {
    run("gcc warning", test_gcc_warning);
    run("werror spellings are normalised", test_werror_spellings_are_normalised);
    run("no flag fatal and note", test_no_flag_fatal_and_note);
    run("colons in paths and non flag brackets", test_colons_in_paths_and_non_flag_brackets);
    run("non diagnostic lines rejected", test_non_diagnostic_lines_rejected);
    run("file name too long rejected", test_file_name_too_long_rejected);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Scan for : followed by digits, :, digits, : . The first position where that pattern starts
 *    ends the file name. strtoul with an end pointer reads the numbers.
 *
 * 2. After the kind and ": ", the message runs to the end of the line. If it ends with ], find the
 *    matching last " [" with strrchr-like logic, and check that the bracket starts with -W.
 *
 * 3. Normalising: if the flag starts with -Werror=, the name is what follows, prefixed with -W. If
 *    it contains ,, take the part after the last comma.
 */
