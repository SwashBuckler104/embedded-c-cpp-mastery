/*
 * Exercise 01 - warm-up (10 min) - Quiz: CMake building blocks
 *
 * Match each CMake construct to what it does.
 *
 *   #   Construct
 *   1   target_include_directories(lib PRIVATE inc)
 *   2   target_include_directories(lib PUBLIC inc)
 *   3   target_include_directories(lib INTERFACE inc)
 *   4   add_library(lib STATIC a.c b.c)
 *   5   target_link_libraries(app PRIVATE lib)
 *   6   $<$<CONFIG:Debug>:TRACE=1>
 *   7   option(WITH_GPS "..." ON)
 *   8   -DCMAKE_TOOLCHAIN_FILE=cmake/arm-none-eabi.cmake
 *   9   FetchContent_Declare(...) + FetchContent_MakeAvailable(...)
 *   10  enable_testing() + add_test(NAME t COMMAND t)
 *   11  file(GLOB ... CONFIGURE_DEPENDS ...)
 *   12  CMakePresets.json
 *
 * Effects:
 *
 * - a: links app against lib and gives it lib's PUBLIC and INTERFACE usage requirements
 * - b: named, shareable configure, build and test settings (cmake --preset debug)
 * - c: the setting applies to the library's sources and to everything that links it
 * - d: registers a test that ctest can run, filter and label
 * - e: the setting applies to the library's own sources only
 * - f: a cached boolean the user can switch at configure time (-DWITH_GPS=OFF)
 * - g: lists files matching a pattern, and re-checks the list on every build
 * - h: a value decided per configuration when the build system is generated
 * - i: builds an archive of object files to be linked into other targets
 * - j: downloads (or finds) a dependency at configure time and adds its targets to the build
 * - k: the setting applies only to what links the library (typical for header-only libraries)
 * - l: selects the cross compiler, target flags and sysroot before the project's languages
 *   are enabled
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

/* ===================== YOUR ANSWERS ===================== */

static const char *const answers[] = {
    "?", /*  1: target_include_directories(lib PRIVATE inc) */
    "?", /*  2: target_include_directories(lib PUBLIC inc) */
    "?", /*  3: target_include_directories(lib INTERFACE inc) */
    "?", /*  4: add_library(lib STATIC a.c b.c) */
    "?", /*  5: target_link_libraries(app PRIVATE lib) */
    "?", /*  6: $<$<CONFIG:Debug>:TRACE=1> */
    "?", /*  7: option(WITH_GPS "..." ON) */
    "?", /*  8: -DCMAKE_TOOLCHAIN_FILE=cmake/arm-none-eabi.cmake */
    "?", /*  9: FetchContent_Declare(...) + FetchContent_MakeAvailable(...) */
    "?", /* 10: enable_testing() + add_test(NAME t COMMAND t) */
    "?", /* 11: file(GLOB ... CONFIGURE_DEPENDS ...) */
    "?", /* 12: CMakePresets.json */
};

/* ============ CHECKS (no need to edit below) ============ */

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

/*
 * HINTS (read one at a time)
 *
 * 1. PRIVATE is "for me", INTERFACE is "for my users", PUBLIC is "for both".
 *
 * 2. A toolchain file must be given on the first configure of a build tree: compiler detection
 *    happens once.
 *
 * 3. file(GLOB ... CONFIGURE_DEPENDS) re-scans for new files at build time. FetchContent
 *    downloads a dependency (pinned to a tag) at configure time.
 */
