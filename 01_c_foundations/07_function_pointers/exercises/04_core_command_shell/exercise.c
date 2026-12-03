/*
 * Exercise 04 - core (30-40 min) - A table-driven UART command shell
 *
 * Most firmware has a debug shell on a UART: type set rate 200 and the device obeys. The
 * classic implementation is a const table of commands with handler function pointers, and a
 * dispatcher that tokenises the line, finds the command and checks the argument count before
 * calling the handler.
 *
 *     typedef enum {
 *         SH_OK, SH_EMPTY, SH_UNKNOWN, SH_BAD_ARGS, SH_TOO_MANY_TOKENS, SH_HANDLER_ERROR
 *     } sh_status_t;
 *
 *     // argv[0] is the command name
 *     typedef int (*sh_handler_t)(void *ctx, int argc, char *argv[]);
 *
 *     typedef struct {
 *         const char  *name;
 *         int          min_args;   // not counting the command name
 *         int          max_args;
 *         sh_handler_t handler;
 *         const char  *help;
 *     } sh_command_t;
 *
 *     #define SH_MAX_TOKENS 8
 *
 *     // Tokenise line in place (spaces and tabs separate tokens; runs of blanks count as one),
 *     // look up argv[0] in table (n entries) and call its handler. A handler returning
 *     // non-zero gives SH_HANDLER_ERROR.
 *     sh_status_t sh_execute(const sh_command_t *table, size_t n, void *ctx, char *line);
 *
 * Status rules, in order of checking: no tokens is SH_EMPTY; more than SH_MAX_TOKENS tokens is
 * SH_TOO_MANY_TOKENS; an unknown name is SH_UNKNOWN; an argument count outside [min_args,
 * max_args] is SH_BAD_ARGS (and the handler isn't called).
 *
 * RULES
 *   - No heap, no strtok. Tokens are pointers into line.
 *   - Command names match exactly and case-sensitively.
 *
 *   Expected complexity: O(line length + table size).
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
#include <stdlib.h>
#include <string.h>

typedef enum {
    SH_OK,
    SH_EMPTY,
    SH_UNKNOWN,
    SH_BAD_ARGS,
    SH_TOO_MANY_TOKENS,
    SH_HANDLER_ERROR
} sh_status_t;
typedef int (*sh_handler_t)(void *ctx, int argc, char *argv[]);
typedef struct {
    const char *name;
    int min_args;
    int max_args;
    sh_handler_t handler;
    const char *help;
} sh_command_t;
#define SH_MAX_TOKENS 8

/* ===================== YOUR CODE ===================== */

sh_status_t sh_execute(const sh_command_t *table, size_t n, void *ctx, char *line) {
    /* TODO: tokenise, look up, check argument count, call */
    (void)table;
    (void)n;
    (void)ctx;
    (void)line;
    return SH_EMPTY;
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

typedef struct {
    long rate;
    int led;
    char last_args[64];
    int calls;
} shell_dev_t;

static void remember(shell_dev_t *d, int argc, char *argv[]) {
    d->last_args[0] = '\0';
    for (int i = 0; i < argc; i++) {
        strcat(d->last_args, i ? "|" : "");
        strcat(d->last_args, argv[i]);
    }
    d->calls++;
}

static int h_set(void *ctx, int argc, char *argv[]) {
    shell_dev_t *d = ctx;
    remember(d, argc, argv);
    if (strcmp(argv[1], "rate") == 0) {
        d->rate = strtol(argv[2], NULL, 10);
        return 0;
    }
    return 1; /* unknown parameter */
}

static int h_led(void *ctx, int argc, char *argv[]) {
    shell_dev_t *d = ctx;
    remember(d, argc, argv);
    d->led = argc > 1 ? atoi(argv[1]) : !d->led;
    return 0;
}

static const sh_command_t kTable[] = {
    {"set", 2, 2, h_set, "set <param> <value>"},
    {"led", 0, 1, h_led, "led [0|1]  (toggle without argument)"},
};

static sh_status_t run_cmd(shell_dev_t *d, const char *text) {
    char line[128];
    strcpy(line, text);
    return sh_execute(kTable, 2, d, line);
}

static void test_dispatches_with_arguments(void) {
    shell_dev_t d = {0};
    check_eq((uintmax_t)run_cmd(&d, "set rate 200"), (uintmax_t)SH_OK, __LINE__);
    check_eq((uintmax_t)d.rate, 200, __LINE__);
    check_str(d.last_args, "set|rate|200", __LINE__);
    check_eq((uintmax_t)run_cmd(&d, "  led\t 1  "), (uintmax_t)SH_OK, __LINE__);
    check_eq((uintmax_t)d.led, 1, __LINE__);
    check_eq((uintmax_t)run_cmd(&d, "led"), (uintmax_t)SH_OK, __LINE__);
    check_eq((uintmax_t)d.led, 0, __LINE__);
}

static void test_status_codes(void) {
    shell_dev_t d = {0};
    check_eq((uintmax_t)run_cmd(&d, ""), (uintmax_t)SH_EMPTY, __LINE__);
    check_eq((uintmax_t)run_cmd(&d, "  \t "), (uintmax_t)SH_EMPTY, __LINE__);
    check_eq((uintmax_t)run_cmd(&d, "reboot now"), (uintmax_t)SH_UNKNOWN, __LINE__);
    /* case-sensitive */
    check_eq((uintmax_t)run_cmd(&d, "SET rate 1"), (uintmax_t)SH_UNKNOWN, __LINE__);
    check_eq((uintmax_t)run_cmd(&d, "set rate"), (uintmax_t)SH_BAD_ARGS, __LINE__);
    check_eq((uintmax_t)run_cmd(&d, "led 1 2"), (uintmax_t)SH_BAD_ARGS, __LINE__);
    check_eq((uintmax_t)d.calls, 0, __LINE__); /* handlers not called for any of the above */
    check_eq((uintmax_t)run_cmd(&d, "set gain 2"), (uintmax_t)SH_HANDLER_ERROR, __LINE__);
    check_eq((uintmax_t)d.calls, 1, __LINE__);
}

static void test_token_limit(void) {
    shell_dev_t d = {0};
    /* exactly 8 tokens */
    check_eq((uintmax_t)run_cmd(&d, "a b c d e f g h"), (uintmax_t)SH_UNKNOWN, __LINE__);
    /* 9 */
    check_eq((uintmax_t)run_cmd(&d, "a b c d e f g h i"), (uintmax_t)SH_TOO_MANY_TOKENS, __LINE__);
    check_eq((uintmax_t)run_cmd(&d, "led 1 2 3 4 5 6 7 8"), (uintmax_t)SH_TOO_MANY_TOKENS, __LINE__);
    check_eq((uintmax_t)d.calls, 0, __LINE__);
}

int main(void) {
    run("dispatches with arguments", test_dispatches_with_arguments);
    run("status codes", test_status_codes);
    run("token limit", test_token_limit);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Tokenise with a small state machine: skip blanks, mark a token start, run to the next blank,
 *    and write '\0' there.
 *
 * 2. Count every token, but only store the first SH_MAX_TOKENS, so you can report
 *    SH_TOO_MANY_TOKENS (the same trick as the field splitter in the strings topic).
 *
 * 3. argc - 1 is the number of arguments to compare with min_args and max_args.
 */
