/*
 * Solution 02 - Quiz: predict what `nm` prints
 *
 * nm lists the symbols in an object file with a one-letter type. Upper case means global
 * (external linkage), lower case means local (static):
 *
 *   Letter  Meaning
 *   T / t   code in .text
 *   D / d   initialised data in .data
 *   B / b   zero-initialised data in .bss
 *   R / r   read-only data in .rodata
 *   U       undefined: used here, defined in another object
 *
 * TASK
 *   The PROGRAM part below defines 13 numbered symbols. Predict the nm letter for each one
 *   when that part is compiled on its own with gcc -O0 (GCC and Clang agree on every one).
 *   Write each answer as the letter, then "global" (upper case in nm), "local" (lower
 *   case) or "undefined" (for U). For example "t local" means t, and "u undefined" means U.
 *   The answer check ignores case, hence the extra word.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g solution.c -o solution && ./solution
 *
 *   Run it to see every answer PASS.
 *   Then check yourself for real: -DNM_SUBJECT compiles only the PROGRAM part, and -c
 *   stops before linking, so the two undefined symbols are fine:
 *     gcc -std=c17 -O0 -c -DNM_SUBJECT solution.c -o subject.o && nm subject.o
 */

/* ========= PROGRAM (predict nm for this part: don't change it) ========= */

#ifdef NM_SUBJECT

#include <stdint.h>

uint32_t rx_count;                       /*  1 */
uint32_t baud = 115200;                  /*  2 */
static uint8_t s_state;                  /*  3 */
static int16_t s_trim = -4;              /*  4 */
const uint16_t kCrcPoly = 0x1021;        /*  5 */
static const char kName[] = "uart1";     /*  6 */
extern void board_led(int on);           /*  7 */
extern uint32_t g_ticks;                 /*  8 */
const char *banner = "boot";             /*  9 */

static void set_state(uint8_t s) {       /* 10 */
    s_state = s;
}

void uart_isr(void) {                    /* 11 */
    rx_count++;
    set_state((uint8_t)(s_state + 1u));
    board_led((int)(g_ticks & 1u));
    (void)kName[s_trim + 4];
}

int16_t uart_trim(void) {                /* 12 */
    static int16_t calls;                /* 13 */
    calls++;
    return (int16_t)(s_trim + calls);
}

#else /* the quiz itself: everything below */

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== ANSWERS ===================== */

static const char *const answers[] = {
    "b global",    /*  1: rx_count: no initialiser, so zero-filled .bss */
    "d global",    /*  2: baud: non-zero initial value, stored in .data */
    "b local",     /*  3: s_state: static and zero, .bss, lower case */
    "d local",     /*  4: s_trim: static with -4, .data, lower case */
    "r global",    /*  5: kCrcPoly: const object, .rodata */
    "r local",     /*  6: kName: static const array, .rodata, lower case */
    "u undefined", /*  7: board_led: declared extern and called, defined elsewhere */
    "u undefined", /*  8: g_ticks: declared extern and read, defined elsewhere */
    "d global",    /*  9: banner: the pointer is not const, so it is .data */
    "t local",     /* 10: set_state: static function, lower-case t */
    "t global",    /* 11: uart_isr: ordinary function, .text */
    "t global",    /* 12: uart_trim: ordinary function, .text */
    "b local",     /* 13: calls: static local, zero: calls.0 (GCC), uart_trim.calls (Clang) */
};

/* ============ CHECKS (same as exercise.c) ============ */

static const uint32_t answer_hashes[] = {
    0x03DF15C4u,
    0xB28FA462u,
    0xFD0D6C7Eu,
    0x0D4182FCu,
    0x012AD6D4u,
    0x243030EEu,
    0x6A7D3A24u,
    0x6A7D3A24u,
    0xB28FA462u,
    0xC36ABFECu,
    0x30D467F2u,
    0x30D467F2u,
    0xFD0D6C7Eu,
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

static void test_nm_symbol_quiz(void) { check_answers(); }

int main(void) {
    test_nm_symbol_quiz();

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

#endif /* NM_SUBJECT */
