/*
 * Exercise 06 - core (20-25 min) - A firmware assert macro
 *
 * <assert.h> prints to stderr and calls abort(). Neither means anything on an
 * MCU. Firmware asserts instead record WHERE they failed (file, line and the
 * expression's text) in a crash log that survives the reset, and then trigger
 * the reset. Write the macro layer and the small runtime behind it:
 *
 *     typedef void (*assert_handler_t)(const char *file, int line, const char *expr);
 *
 *     void assert_set_handler(assert_handler_t h);  // NULL restores the default
 *     void assert_fail(const char *file, int line, const char *expr);  // calls the handler
 *     const assert_record_t *assert_last_failure(void);  // the default handler's record
 *
 *     #define EMB_ASSERT(cond)              // on failure: assert_fail(__FILE__, __LINE__, "cond")
 *     #define EMB_STATIC_ASSERT(cond, msg)  // a compile-time check, at file or block scope
 *
 * RULES
 *   - EMB_ASSERT(x > 0) reports the expression text exactly as written: "x > 0".
 *   - cond is evaluated exactly once, whether it passes or fails.
 *   - EMB_ASSERT is a single statement: it works as the body of an if without
 *     braces followed by else, and it needs a trailing ;.
 *   - The default handler (when none is set) records the failure in a static
 *     "crash record" returned by assert_last_failure(), standing in for a
 *     reset. Never call abort or printf.
 *   - The handler pointer and the crash record are private (static).
 *
 *   Expected complexity: O(1).
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

typedef void (*assert_handler_t)(const char *file, int line, const char *expr);

typedef struct {
    const char *file;
    int line;
    const char *expr;
    unsigned count;
} assert_record_t;

/* ===================== YOUR CODE ===================== */

/* TODO: report failures; evaluate cond once; make it a single statement */
#define EMB_ASSERT(cond) ((void)(cond))
/* TODO: a real compile-time check */
#define EMB_STATIC_ASSERT(cond, msg) _Static_assert(1, msg)

/* TODO: a private handler pointer and crash record */

void assert_set_handler(assert_handler_t h) {
    (void)h;
}

void assert_fail(const char *file, int line, const char *expr) {
    (void)file;
    (void)line;
    (void)expr;
}

const assert_record_t *assert_last_failure(void) {
    static const assert_record_t none = {NULL, 0, NULL, 0};
    return &none;
}

/* ============ CHECKS (no need to edit below) ============ */

EMB_STATIC_ASSERT(sizeof(int) >= 2, "file-scope static assert works");

static int failures = 0;

static int check(int ok, int line) {
    if (!ok) {
        printf("      line %d: check failed\n", line);
        failures++;
    }
    return ok;
}

static void check_eq(long got, long want, int line) {
    if (got != want) {
        printf("      line %d: got %ld, expected %ld\n", line, got, want);
        failures++;
    }
}

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

/* A test handler that records what it was given. */
static int g_line;
static const char *g_expr;
static const char *g_file;
static int g_calls;

static void capture(const char *file, int line, const char *expr) {
    g_file = file;
    g_line = line;
    g_expr = expr;
    g_calls++;
}

static int g_evals;
static int counted(int v) {
    g_evals++;
    return v;
}

static void test_reports_text_file_and_line(void) {
    assert_set_handler(capture);
    g_calls = 0;
    int x = -3;
    int expected_line = __LINE__ + 1;
    EMB_ASSERT(x > 0);
    check_eq(g_calls, 1, __LINE__);
    check(g_expr != NULL && strcmp(g_expr, "x > 0") == 0, __LINE__);
    check_eq(g_line, expected_line, __LINE__);
    check(g_file != NULL && strcmp(g_file, __FILE__) == 0, __LINE__);
    EMB_ASSERT(x < 0 || x > 100); /* passes: no call */
    check_eq(g_calls, 1, __LINE__);
    assert_set_handler(NULL);
}

static void test_condition_evaluated_once(void) {
    assert_set_handler(capture);
    g_calls = 0;
    g_evals = 0;
    EMB_ASSERT(counted(1));
    check_eq(g_evals, 1, __LINE__);
    EMB_ASSERT(counted(0));
    check_eq(g_evals, 2, __LINE__);
    check_eq(g_calls, 1, __LINE__);
    assert_set_handler(NULL);
}

static void test_single_statement_in_if_else(void) {
    assert_set_handler(capture);
    g_calls = 0;
    int mode = 2;
    if (mode == 1)
        EMB_ASSERT(mode == 1);
    else
        EMB_ASSERT(mode == 1); /* fails */
    check_eq(g_calls, 1, __LINE__);
    assert_set_handler(NULL);
}

static void test_default_handler_keeps_a_crash_record(void) {
    assert_set_handler(NULL);
    unsigned before = assert_last_failure()->count;
    int sensor_ok = 0;
    EMB_ASSERT(sensor_ok);
    const assert_record_t *r = assert_last_failure();
    check_eq((long)r->count, (long)before + 1, __LINE__);
    check(r->expr != NULL && strcmp(r->expr, "sensor_ok") == 0, __LINE__);
    check(r->line > 0, __LINE__);
}

static void test_block_scope_static_assert(void) {
    EMB_STATIC_ASSERT(sizeof(char) == 1, "block-scope static assert works");
    check(true, __LINE__);
}

int main(void) {
    run("reports text, file and line", test_reports_text_file_and_line);
    run("condition evaluated once", test_condition_evaluated_once);
    run("single statement in if/else", test_single_statement_in_if_else);
    run("default handler keeps a crash record", test_default_handler_keeps_a_crash_record);
    run("block-scope static assert", test_block_scope_static_assert);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. #cond turns the argument into a string literal. __FILE__ and __LINE__
 *    expand where the macro is USED, which is what you want.
 *
 * 2. #define EMB_ASSERT(cond) do { if (!(cond)) assert_fail(__FILE__, __LINE__, #cond); } while (0)
 *    The parentheses around cond matter for EMB_ASSERT(a || b).
 *
 * 3. EMB_STATIC_ASSERT can simply map to C11's _Static_assert(cond, msg).
 */
