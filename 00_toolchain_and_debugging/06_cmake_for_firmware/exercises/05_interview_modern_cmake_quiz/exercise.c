/*
 * Exercise 05 - interview (10 min) - Quiz: modern CMake
 *
 * True or false?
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
    "?", /*  1: include_directories() and add_definitions() are the preferred way to set
            include paths and macros in modern CMake. */
    "?", /*  2: Usage requirements marked PUBLIC propagate transitively through
            target_link_libraries. */
    "?", /*  3: CMAKE_BUILD_TYPE is meaningful for multi-config generators such as Ninja
            Multi-Config or Visual Studio. */
    "?", /*  4: A toolchain file can be switched on an existing build directory by re-running
            cmake with a different -DCMAKE_TOOLCHAIN_FILE. */
    "?", /*  5: An in-source build (cmake . in the source directory) is discouraged. */
    "?", /*  6: target_compile_options(app PRIVATE -Werror) affects targets that link app. */
    "?", /*  7: CTest labels let you run subsets of tests (for example ctest -L unit). */
    "?", /*  8: FetchContent should pin a dependency to a tag or commit rather than a moving
            branch. */
    "?", /*  9: A plain file(GLOB ...) (without CONFIGURE_DEPENDS) notices new source files
            automatically on the next build. */
    "?", /* 10: Generator expressions are evaluated when CMakeLists.txt is read, like if(). */
    "?", /* 11: target_compile_features(lib PUBLIC c_std_11) states a language requirement
            that consumers inherit. */
    "?", /* 12: For firmware, the linker script is usually attached with
            target_link_options(fw PRIVATE -T...). */
};

/* ============ CHECKS (no need to edit below) ============ */

static const uint32_t answer_hashes[] = {
    0x0B069958u,
    0x4DB211E5u,
    0x0B069958u,
    0x0B069958u,
    0x4DB211E5u,
    0x0B069958u,
    0x4DB211E5u,
    0x4DB211E5u,
    0x0B069958u,
    0x0B069958u,
    0x4DB211E5u,
    0x4DB211E5u,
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

static void test_modern_cmake_quiz(void) { check_answers(); }

int main(void) {
    test_modern_cmake_quiz();

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Modern CMake is target-based: properties live on targets and flow along target_link_libraries
 *    according to PRIVATE, PUBLIC and INTERFACE. Directory-wide commands leak settings everywhere.
 *
 * 2. Generator expressions are evaluated at generation time, per configuration, after all
 *    CMakeLists have been read. That's why they work with multi-config generators.
 *
 * 3. The compiler is detected once per build tree and cached. Changing toolchains means a new
 *    build directory.
 */
