/*
 * Exercise 07 - interview (10 min) - Quiz: read these declarations
 *
 * Match each declaration to its meaning.
 *
 *   #  Declaration
 *   1  int *a[8];
 *   2  int (*a)[8];
 *   3  int (*f)(void);
 *   4  int *f(void);
 *   5  void (*handlers[4])(uint32_t);
 *   6  uint8_t (*get_buf(void))[64];
 *   7  void (*signal(int sig, void (*fn)(int)))(int);
 *   8  const char *const names[3];
 *
 *   Letter  Meaning
 *   a       function taking no arguments, returning a pointer to an array of 64 uint8_t
 *   b       array of 8 pointers to int
 *   c       array of 3 const pointers to const char
 *   d       pointer to a function taking no arguments and returning int
 *   e       pointer to an array of 8 int
 *   f       function taking an int and a pointer to a function (int -> void),
 *           returning a pointer to a function (int -> void)
 *   g       function taking no arguments and returning a pointer to int
 *   h       array of 4 pointers to functions taking uint32_t and returning void
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   Fill in the answers[] array below, then build and run. Each answer prints
 *   PASS or FAIL. solution.c has the answers with explanations.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>

/* ============ PROGRAM (read it, run it, debug it: don't change it) ============ */

/* The answer key itself is checked by the compiler. The quiz declarations are
 * repeated below as declarations only (never defined, never evaluated), and
 * each one's type must match the type the chosen meaning spells out. */
extern int *q1[8];
extern int (*q2)[8];
extern int (*q3)(void);
int *q4(void);
extern void (*q5[4])(uint32_t);
uint8_t (*q6(void))[64];
void (*q7(int sig, void (*fn)(int)))(int);
extern const char *const q8[3];

typedef void handler_t(uint32_t);
typedef void sig_fn_t(int);
_Static_assert(_Generic(&q1, int *(*)[8]: 1, default: 0), "1 = b: array of 8 int*");
_Static_assert(_Generic(&q2, int (**)[8]: 1, default: 0), "2 = e: pointer to int[8]");
_Static_assert(_Generic(&q3, int (**)(void): 1, default: 0), "3 = d: pointer to function");
_Static_assert(_Generic(&q4, int *(*)(void): 1, default: 0), "4 = g: function returning int*");
_Static_assert(_Generic(&q5, handler_t *(*)[4]: 1, default: 0), "5 = h: array of 4 fn ptrs");
_Static_assert(_Generic(&q6, uint8_t (*(*)(void))[64]: 1, default: 0), "6 = a");
_Static_assert(_Generic(&q7, sig_fn_t *(*)(int, sig_fn_t *): 1, default: 0), "7 = f");
_Static_assert(_Generic(&q8, const char *const (*)[3]: 1, default: 0), "8 = c");

/* ===================== YOUR ANSWERS ===================== */

static const char *const answers[] = {
    "?", /*  1: int *a[8]; */
    "?", /*  2: int (*a)[8]; */
    "?", /*  3: int (*f)(void); */
    "?", /*  4: int *f(void); */
    "?", /*  5: void (*handlers[4])(uint32_t); */
    "?", /*  6: uint8_t (*get_buf(void))[64]; */
    "?", /*  7: void (*signal(int sig, void (*fn)(int)))(int); */
    "?", /*  8: const char *const names[3]; */
};

/* ============ CHECKS (no need to edit below) ============ */

static const uint32_t answer_hashes[] = {
    0xE70C2DE5u,
    0xE00C22E0u,
    0xE10C2473u,
    0xE20C2606u,
    0xED0C3757u,
    0xE40C292Cu,
    0xE30C2799u,
    0xE60C2C52u,
};

static int failures = 0;

/* Answers are compared by hash (FNV-1a of the lower-cased, trimmed text),
 * so this file does not give them away. */
static uint32_t answer_hash(const char *s) {
    uint32_t h = 2166136261u;
    int pending_space = 0;
    while (*s == ' ' || *s == '\t') {
        s++;
    }
    for (; *s != '\0'; s++) {
        if (*s == ' ' || *s == '\t') {
            pending_space = 1;
            continue;
        }
        if (pending_space) {
            h = (h ^ (uint32_t)' ') * 16777619u;
            pending_space = 0;
        }
        h = (h ^ (uint32_t)(unsigned char)tolower((unsigned char)*s)) * 16777619u;
    }
    return h;
}

static void check_answers(void) {
    const size_t n = sizeof answers / sizeof answers[0];
    for (size_t i = 0; i < n; i++) {
        const int ok = answer_hash(answers[i]) == answer_hashes[i];
        printf("%s  answer %zu: \"%s\"\n", ok ? "PASS" : "FAIL", i + 1, answers[i]);
        if (!ok) {
            failures++;
        }
    }
}

static void test_declaration_quiz(void) { check_answers(); }

int main(void) {
    test_declaration_quiz();

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Start at the name. Go right as far as you can (arrays [], calls ()), until you hit a ) or the
 *    end. Then go left (pointers *, qualifiers). Jump out of the parentheses and repeat.
 *
 * 2. [] and () bind tighter than *. That's why int *a[8] is an array (of pointers), and the
 *    parentheses in int (*a)[8] make a a pointer first.
 *
 * 3. For 7, find the name signal. It's followed by (...), so it's a function. Its result is *, a
 *    pointer, to (int) (a function taking int) returning void. Real code writes typedef void
 *    (*sighandler_t)(int); sighandler_t signal(int, sighandler_t);.
 *
 * FOLLOW-UP QUESTIONS
 *   - Rewrite 5, 6 and 7 with typedefs so they're readable. Which style does MISRA prefer?
 *   - Where would the array in 8 be placed on an MCU, and why does the second const matter for
 *     that? (Without it the pointer array must be in RAM. See
 *     03_memory_deep_dive/01_storage_layout.)
 */
