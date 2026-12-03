/*
 * macro_pitfalls.c - why every macro needs parentheses, and why inline functions are safer
 *
 * The preprocessor substitutes text before the compiler sees anything. It
 * knows nothing about types, precedence or evaluation order. So every
 * function-like macro needs parentheses around each parameter and around the
 * whole body, and arguments with side effects (i++) are dangerous. A static
 * inline function has none of these problems.
 *
 * To see what the preprocessor produced, run:  gcc -E macro_pitfalls.c | tail -60
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g macro_pitfalls.c -o macro_pitfalls && ./macro_pitfalls
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#define SQUARE_BAD(x) x * x
#define SQUARE(x) ((x) * (x))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

static inline int32_t max_i32(int32_t a, int32_t b) {
    return a > b ? a : b;
}

static int g_errors;
static int g_logged;

static void log_event(int code) {
    g_logged += code;
}

/* Two statements: broken as the body of an if without braces. */
#define LOG_BAD(code) \
    log_event(code);  \
    g_errors++

/* do { ... } while (0) makes it one statement that needs a trailing ;. */
#define LOG(code)        \
    do {                 \
        log_event(code); \
        g_errors++;      \
    } while (0)

#define STR(x) #x
#define XSTR(x) STR(x) /* expand the argument first, then stringise */
#define FW_MAJOR 3
#define CONCAT(a, b) a##b

int main(void) {
    printf("--- 1. Parenthesise each parameter and the whole body ---\n");
    printf("SQUARE_BAD(1 + 2) = %d   (1 + 2 * 1 + 2)\n", SQUARE_BAD(1 + 2));
    printf("SQUARE(1 + 2)     = %d\n", SQUARE(1 + 2));
    printf("100 / SQUARE(5)   = %d   (without the outer parentheses: 100 / 5 * 5 = 100)\n",
           100 / SQUARE(5));

    printf("\n--- 2. A macro may evaluate an argument twice ---\n");
    int i = 5, j = 3;
    int m = MAX(i++, j); /* ((i++) > (j) ? (i++) : (j)): i++ runs twice */
    printf("MAX(i++, j) with i = 5:      result %d, i is now %d\n", m, i);
    i = 5;
    int32_t f = max_i32(i++, j); /* a function evaluates each argument once */
    printf("max_i32(i++, j) with i = 5:  result %d, i is now %d\n", (int)f, i);

    printf("\n--- 3. Multi-statement macros need do { } while (0) ---\n");
    bool fault = false;
    /* if (fault) LOG_BAD(7); would expand to:  if (fault) log_event(7); g_errors++;
     * so g_errors++ would run every time. Braces save LOG_BAD here: */
    if (fault) {
        LOG_BAD(7);
    }
    if (fault)
        LOG(7); /* one statement: safe even without braces */
    printf("no fault, so g_errors = %d and g_logged = %d\n", g_errors, g_logged);

    printf("\n--- 4. # makes a string, ## pastes tokens ---\n");
    printf("STR(FW_MAJOR)  = \"%s\"   (# uses the argument as written)\n", STR(FW_MAJOR));
    printf("XSTR(FW_MAJOR) = \"%s\"         (expanded first, then stringised)\n",
           XSTR(FW_MAJOR));
    int CONCAT(sensor, _count) = 4; /* declares a variable named sensor_count */
    printf("CONCAT(sensor, _count) declared sensor_count = %d\n", sensor_count);

    printf("\n--- 5. __FILE__, __LINE__ and __STDC_VERSION__ ---\n");
    printf("__LINE__ here is %d   (__FILE__ gives the file name as passed to gcc)\n", __LINE__);
    printf("__STDC_VERSION__ = %ldL   (C17)\n", (long)__STDC_VERSION__);
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. Parenthesise each parameter and the whole body ---
 *   SQUARE_BAD(1 + 2) = 5   (1 + 2 * 1 + 2)
 *   SQUARE(1 + 2)     = 9
 *   100 / SQUARE(5)   = 4   (without the outer parentheses: 100 / 5 * 5 = 100)
 *
 *   --- 2. A macro may evaluate an argument twice ---
 *   MAX(i++, j) with i = 5:      result 6, i is now 7
 *   max_i32(i++, j) with i = 5:  result 5, i is now 6
 *
 *   --- 3. Multi-statement macros need do { } while (0) ---
 *   no fault, so g_errors = 0 and g_logged = 0
 *
 *   --- 4. # makes a string, ## pastes tokens ---
 *   STR(FW_MAJOR)  = "FW_MAJOR"   (# uses the argument as written)
 *   XSTR(FW_MAJOR) = "3"         (expanded first, then stringised)
 *   CONCAT(sensor, _count) declared sensor_count = 4
 *
 *   --- 5. __FILE__, __LINE__ and __STDC_VERSION__ ---
 *   __LINE__ here is 85   (__FILE__ gives the file name as passed to gcc)
 *   __STDC_VERSION__ = 201710L   (C17)
 */
