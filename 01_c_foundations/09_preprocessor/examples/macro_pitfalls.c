/*
 * macro_pitfalls.c - the preprocessor substitutes text before the compiler
 * sees anything. It knows nothing about types, precedence or evaluation, so
 * every function-like macro needs parentheses, and side effects in arguments
 * are dangerous. static inline functions avoid all of it.
 */
#include <stdbool.h>
#include <stdint.h>

#include "emb_test.h"

#define SQUARE_BAD(x) x * x
#define SQUARE(x) ((x) * (x))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

static inline int32_t max_i32(int32_t a, int32_t b) { return a > b ? a : b; }

TEST(parenthesise_parameters_and_the_whole_body) {
    CHECK_EQ(SQUARE_BAD(1 + 2), 5);    /* 1 + 2 * 1 + 2 */
    CHECK_EQ(SQUARE(1 + 2), 9);
    CHECK_EQ(100 / SQUARE(5), 4);      /* without outer parens: 100 / 5 * 5 == 100 */
}

TEST(arguments_may_be_evaluated_twice) {
    int i = 5, j = 3;
    int m = MAX(i++, j); /* expands to ((i++) > (j) ? (i++) : (j)) */
    CHECK_EQ(m, 6);      /* the larger value was read after the first increment */
    CHECK_EQ(i, 7);      /* incremented twice */
    i = 5;
    int32_t f = max_i32(i++, j); /* a function evaluates each argument once */
    CHECK_EQ(f, 5);
    CHECK_EQ(i, 6);
}

static int g_errors;
static int g_logged;
static void log_event(int code) { g_logged += code; }

#define LOG_BAD(code) log_event(code); g_errors++
#define LOG(code)            \
    do {                     \
        log_event(code);     \
        g_errors++;          \
    } while (0)

TEST(multi_statement_macros_need_do_while_0) {
    g_errors = 0;
    bool fault = false;
    /* if (fault) LOG_BAD(7); expands to: if (fault) log_event(7); g_errors++;
     * GCC/Clang warn (-Wmisleading-indentation) only when the layout misleads. */
    if (fault) {
        LOG_BAD(7);
    }
    if (fault)
        LOG(7); /* one statement, safe even without braces, and needs the ; */
    CHECK_EQ(g_errors, 0);
    CHECK_EQ(g_logged, 0);
}

#define STR(x) #x
#define XSTR(x) STR(x) /* expand first, then stringise */
#define FW_MAJOR 3
#define CONCAT(a, b) a##b

TEST(stringise_and_paste) {
    CHECK_STR(STR(FW_MAJOR), "FW_MAJOR"); /* # applies before expansion */
    CHECK_STR(XSTR(FW_MAJOR), "3");
    int CONCAT(sensor, _count) = 4; /* declares sensor_count */
    CHECK_EQ(sensor_count, 4);
}

#define CHECK_RANGE(v, lo, hi) ((v) >= (lo) && (v) <= (hi))
#define LOG_AT(fmt, ...) emb_log_at(__FILE__, __LINE__, fmt, __VA_ARGS__)

static int g_last_line;
static void emb_log_at(const char *file, int line, const char *fmt, int value) {
    (void)file;
    (void)fmt;
    (void)value;
    g_last_line = line;
}

TEST(predefined_and_variadic_macros) {
    int expected_line = __LINE__ + 1;
    LOG_AT("rpm=%d", 1500);
    CHECK_EQ(g_last_line, expected_line);
    CHECK(CHECK_RANGE(5, 0, 10));
    CHECK(__STDC_VERSION__ >= 201710L); /* we compile as C17 */
}
