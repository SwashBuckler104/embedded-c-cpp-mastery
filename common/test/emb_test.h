/*
 * emb_test.h - a minimal unit-test harness usable from both C (C17) and C++ (C++20).
 *
 * Design goals (the same ones you would have for an on-target self-test):
 *   - no heap, no exceptions, no external dependencies
 *   - tests register themselves (no list to maintain in main)
 *   - failures print file:line and the expression, the process exit code is
 *     non-zero if anything failed, so CTest and CI can consume it
 *
 * Usage:
 *     #include "emb_test.h"
 *
 *     TEST(adds_small_numbers) {
 *         CHECK_EQ(add(2, 3), 5);
 *         CHECK(add(0, 0) == 0);
 *     }
 *
 * main() lives in emb_test_main.c and is linked in by CMake. Run a subset with
 *     ./ex_xxx <substring>      (only tests whose name contains <substring>)
 *
 * Registration uses __attribute__((constructor)) in C and a static object in
 * C++. Both GCC and Clang support the attribute on every target this course uses.
 */
#ifndef EMB_TEST_H
#define EMB_TEST_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*emb_test_fn)(void);

void emb_test_register(const char *name, emb_test_fn fn);

/* Each returns 1 on pass, 0 on fail (and records/prints the failure). */
int emb_check(int ok, const char *expr, const char *file, int line);
int emb_check_eq_u(uintmax_t a, uintmax_t b, const char *ea, const char *eb, const char *file,
                   int line);
int emb_check_eq_ptr(const void *a, const void *b, const char *ea, const char *eb,
                     const char *file, int line);
int emb_check_str(const char *a, const char *b, const char *ea, const char *eb, const char *file,
                  int line);
int emb_check_mem(const void *a, const void *b, size_t n, const char *ea, const char *eb,
                  const char *file, int line);
int emb_check_near(double a, double b, double tol, const char *ea, const char *eb,
                   const char *file, int line);

/* Answer files for "predict the output" and quiz exercises. */
/* Reads the file named by the EMB_ANSWER_FILE compile definition into buf
 * (NUL-terminated). Returns the number of bytes read, or -1 on error. */
long emb_read_answer_file(const char *path, char *buf, size_t buf_size);
/* Compares the answer file line-by-line with `expected` (lines separated by
 * '\n'). Leading/trailing whitespace on each line, blank lines and lines
 * starting with '#' are ignored. Prints a diff-style report on mismatch. */
int emb_check_answer_text(const char *path, const char *expected, const char *file, int line);
/* Same, but `hashes` holds the FNV-1a hash of each expected normalised line
 * (lower-cased, inner whitespace collapsed). Lets quiz tests check answers
 * without printing them in the test source. */
int emb_check_answer_hashes(const char *path, const uint32_t *hashes, size_t count,
                            const char *file, int line);
uint32_t emb_fnv1a(const char *s);

/* Number of failed checks so far (useful in custom reporting). */
int emb_test_failures(void);

#ifdef __cplusplus
}
#endif

/* ------------------------------------------------------------------------ */
/* Registration                                                              */
/* ------------------------------------------------------------------------ */
#ifdef __cplusplus
struct EmbTestRegistrar {
    EmbTestRegistrar(const char *name, emb_test_fn fn) { emb_test_register(name, fn); }
};
#define TEST(name)                                                           \
    static void emb_test_##name(void);                                       \
    static const EmbTestRegistrar emb_test_reg_##name(#name, emb_test_##name); \
    static void emb_test_##name(void)
#else
#define TEST(name)                                                          \
    static void emb_test_##name(void);                                      \
    __attribute__((constructor)) static void emb_test_reg_##name(void) {    \
        emb_test_register(#name, emb_test_##name);                          \
    }                                                                       \
    static void emb_test_##name(void)
#endif

/* ------------------------------------------------------------------------ */
/* Checks. CHECK_* keep going on failure; REQUIRE* return from the test.     */
/* ------------------------------------------------------------------------ */
#define CHECK(cond) ((void)emb_check(((cond) ? 1 : 0), #cond, __FILE__, __LINE__))

/* Integer equality. Both sides are converted to uintmax_t, so values of the
 * same type compare exactly (negative numbers too, since the conversion is
 * modular). The failure message prints both signed and hex forms. */
#define CHECK_EQ(a, b) \
    ((void)emb_check_eq_u((uintmax_t)(a), (uintmax_t)(b), #a, #b, __FILE__, __LINE__))
#define CHECK_NE(a, b) CHECK((uintmax_t)(a) != (uintmax_t)(b))
#define CHECK_EQ_PTR(a, b) \
    ((void)emb_check_eq_ptr((const void *)(a), (const void *)(b), #a, #b, __FILE__, __LINE__))
#define CHECK_STR(a, b) ((void)emb_check_str((a), (b), #a, #b, __FILE__, __LINE__))
#define CHECK_MEM(a, b, n) ((void)emb_check_mem((a), (b), (n), #a, #b, __FILE__, __LINE__))
#define CHECK_NEAR(a, b, tol) \
    ((void)emb_check_near((double)(a), (double)(b), (double)(tol), #a, #b, __FILE__, __LINE__))

#define REQUIRE(cond)                                                \
    do {                                                             \
        if (!emb_check(((cond) ? 1 : 0), #cond, __FILE__, __LINE__)) \
            return;                                                  \
    } while (0)
#define REQUIRE_EQ(a, b)                                                                    \
    do {                                                                                    \
        if (!emb_check_eq_u((uintmax_t)(a), (uintmax_t)(b), #a, #b, __FILE__, __LINE__)) \
            return;                                                                         \
    } while (0)

#define CHECK_ANSWER_TEXT(expected) \
    ((void)emb_check_answer_text(EMB_ANSWER_FILE, (expected), __FILE__, __LINE__))
#define CHECK_ANSWER_HASHES(hashes) \
    ((void)emb_check_answer_hashes(EMB_ANSWER_FILE, (hashes),                       \
                                   sizeof(hashes) / sizeof((hashes)[0]), __FILE__, __LINE__))

#endif /* EMB_TEST_H */
