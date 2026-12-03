/*
 * Solution 06 - A firmware assert macro
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 *
 * EMB_ASSERT is one statement (do { } while (0)), evaluates cond once, gets
 * the text with #cond, and takes __FILE__ and __LINE__ at the point of use.
 * The runtime keeps its handler and crash record static (private). On a real
 * target the record would live in a RAM section that the startup code does
 * not clear, and the default handler would end with NVIC_SystemReset().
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

/* ===================== SOLUTION ===================== */

#define EMB_ASSERT(cond)                            \
    do {                                            \
        if (!(cond)) {                              \
            assert_fail(__FILE__, __LINE__, #cond); \
        }                                           \
    } while (0)

#define EMB_STATIC_ASSERT(cond, msg) _Static_assert(cond, msg)

static assert_record_t s_record; /* on target: in a no-init RAM section */

static void default_handler(const char *file, int line, const char *expr) {
    s_record.file = file;
    s_record.line = line;
    s_record.expr = expr;
    s_record.count++;
    /* on target: NVIC_SystemReset(); */
}

static assert_handler_t s_handler = default_handler;

void assert_set_handler(assert_handler_t h) {
    s_handler = h != NULL ? h : default_handler;
}

void assert_fail(const char *file, int line, const char *expr) {
    s_handler(file, line, expr);
}

const assert_record_t *assert_last_failure(void) {
    return &s_record;
}

/* ============ CHECKS ((same as exercise.c)) ============ */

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
