/*
 * Solution 01 - Quiz: CMake building blocks
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>

/* ===================== ANSWERS ===================== */

static const char *const answers[] = {
    "e", /*  1: target_include_directories(lib PRIVATE inc) */
    "c", /*  2: target_include_directories(lib PUBLIC inc) */
    "k", /*  3: target_include_directories(lib INTERFACE inc) */
    "i", /*  4: add_library(lib STATIC a.c b.c) */
    "a", /*  5: target_link_libraries(app PRIVATE lib) */
    "h", /*  6: $<$<CONFIG:Debug>:TRACE=1> */
    "f", /*  7: option(WITH_GPS "..." ON) */
    "l", /*  8: -DCMAKE_TOOLCHAIN_FILE=cmake/arm-none-eabi.cmake */
    "j", /*  9: FetchContent_Declare(...) + FetchContent_MakeAvailable(...) */
    "d", /* 10: enable_testing() + add_test(NAME t COMMAND t) */
    "g", /* 11: file(GLOB ... CONFIGURE_DEPENDS ...) */
    "b", /* 12: CMakePresets.json */
};

/* ============ CHECKS (same as exercise.c) ============ */

static const uint32_t answer_hashes[] = {
    0xE00C22E0u,
    0xE60C2C52u,
    0xEE0C38EAu,
    0xEC0C35C4u,
    0xE40C292Cu,
    0xED0C3757u,
    0xE30C2799u,
    0xE90C310Bu,
    0xEF0C3A7Du,
    0xE10C2473u,
    0xE20C2606u,
    0xE70C2DE5u,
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

static void test_cmake_concepts_quiz(void) { check_answers(); }

int main(void) {
    test_cmake_concepts_quiz();

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
