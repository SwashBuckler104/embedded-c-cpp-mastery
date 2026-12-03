/*
 * Solution 06 - Parse compiler diagnostics for a CI warning report
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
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

/* ===================== SOLUTION ===================== */

/* If p points at ":<digits>:<digits>: ", store the numbers and return a
 * pointer just past it; otherwise NULL. */
static const char *match_position(const char *p, unsigned *line, unsigned *col) {
    if (p[0] != ':' || !isdigit((unsigned char)p[1])) {
        return NULL;
    }
    char *end;
    unsigned long l = strtoul(p + 1, &end, 10);
    if (end[0] != ':' || !isdigit((unsigned char)end[1])) {
        return NULL;
    }
    unsigned long c = strtoul(end + 1, &end, 10);
    if (end[0] != ':' || end[1] != ' ' || l > 0xFFFFFFFFul || c > 0xFFFFFFFFul) {
        return NULL;
    }
    *line = (unsigned)l;
    *col = (unsigned)c;
    return end + 2;
}

static const char *match_kind(const char *p, diag_kind_t *kind) {
    static const struct {
        const char *text;
        diag_kind_t kind;
    } kinds[] = {{"fatal error: ", DIAG_FATAL},
                 {"error: ", DIAG_ERROR},
                 {"warning: ", DIAG_WARNING},
                 {"note: ", DIAG_NOTE}};
    for (size_t i = 0; i < sizeof kinds / sizeof kinds[0]; i++) {
        size_t n = strlen(kinds[i].text);
        if (strncmp(p, kinds[i].text, n) == 0) {
            *kind = kinds[i].kind;
            return p + n;
        }
    }
    return NULL;
}

bool parse_diagnostic(const char *line, diag_t *out) {
    diag_t d;
    memset(&d, 0, sizeof d);
    const char *rest = NULL;
    const char *colon = line;
    while ((colon = strchr(colon, ':')) != NULL) {
        rest = match_position(colon, &d.line, &d.col);
        if (rest != NULL) {
            break;
        }
        colon++;
    }
    if (rest == NULL || colon == line) {
        return false;
    }
    size_t file_len = (size_t)(colon - line);
    if (file_len >= sizeof d.file) {
        return false;
    }
    memcpy(d.file, line, file_len);
    d.file[file_len] = '\0';

    rest = match_kind(rest, &d.kind);
    if (rest == NULL) {
        return false;
    }
    size_t msg_len = strlen(rest);
    while (msg_len > 0 && (rest[msg_len - 1] == '\n' || rest[msg_len - 1] == '\r')) {
        msg_len--;
    }
    /* Trailing " [-W...]" is the flag. */
    if (msg_len >= 4 && rest[msg_len - 1] == ']') {
        size_t open = msg_len - 1;
        while (open > 0 && rest[open] != '[') {
            open--;
        }
        if (rest[open] == '[' && open > 0 && rest[open - 1] == ' ' &&
            strncmp(rest + open + 1, "-W", 2) == 0) {
            const char *flag = rest + open + 1;
            size_t flag_len = msg_len - 1 - (open + 1);
            const char *comma = NULL;
            for (size_t i = 0; i < flag_len; i++) {
                if (flag[i] == ',') {
                    comma = flag + i;
                }
            }
            char name[64];
            size_t name_len;
            if (comma != NULL) { /* Clang: -Werror,-Wunused-function */
                name_len = flag_len - (size_t)(comma + 1 - flag);
                if (name_len >= sizeof name) {
                    return false;
                }
                memcpy(name, comma + 1, name_len);
            } else if (flag_len > 8 && strncmp(flag, "-Werror=", 8) == 0) { /* GCC */
                name_len = 2 + flag_len - 8;
                if (name_len >= sizeof name) {
                    return false;
                }
                memcpy(name, "-W", 2);
                memcpy(name + 2, flag + 8, flag_len - 8);
            } else {
                name_len = flag_len;
                if (name_len >= sizeof name) {
                    return false;
                }
                memcpy(name, flag, name_len);
            }
            name[name_len] = '\0';
            memcpy(d.flag, name, name_len + 1);
            msg_len = open - 1; /* drop " [flag]" */
        }
    }
    d.message = rest;
    d.message_len = msg_len;
    *out = d;
    return true;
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
