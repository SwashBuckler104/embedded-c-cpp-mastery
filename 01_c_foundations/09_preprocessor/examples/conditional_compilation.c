/*
 * conditional_compilation.c - #if chooses which code gets compiled
 *
 * Firmware uses #if for per-target drivers, debug-only checks and feature
 * flags. Prefer "#if FLAG" over "#ifdef FLAG" for flags with values, and
 * build with -Wundef, so a misspelt or missing flag is visible.
 *
 * Build and run (then try again with -DFEATURE_TELEMETRY=0 and compare):
 *   gcc -std=c17 -Wall -Wextra -g conditional_compilation.c -o conditional_compilation && ./conditional_compilation
 */
#include <stdio.h>

#ifndef FEATURE_TELEMETRY
#define FEATURE_TELEMETRY 1 /* the default; override with -DFEATURE_TELEMETRY=0 */
#endif

#if !defined(__STDC_VERSION__) || __STDC_VERSION__ < 201112L
#error "this code needs C11 or later (_Static_assert, _Alignas)"
#endif

/* Detect the target the way real firmware does. */
#if defined(__ARM_ARCH) && !defined(__aarch64__)
#define TARGET_NAME "32-bit Arm"
#elif defined(__x86_64__)
#define TARGET_NAME "x86_64"
#elif defined(__aarch64__)
#define TARGET_NAME "aarch64"
#else
#define TARGET_NAME "unknown"
#endif

static int telemetry_frames(void) {
#if FEATURE_TELEMETRY
    return 1;
#else
    return 0;
#endif
}

int main(void) {
    printf("--- 1. Feature flags and target detection ---\n");
    printf("FEATURE_TELEMETRY = %d, so telemetry_frames() = %d\n", FEATURE_TELEMETRY,
           telemetry_frames());
    printf("built for: %s\n", TARGET_NAME);
#if defined(__clang__)
    printf("compiler: Clang (it also defines __GNUC__, for compatibility)\n");
#elif defined(__GNUC__)
    printf("compiler: GCC %d\n", __GNUC__);
#endif

    printf("\n--- 2. An unknown name in #if counts as 0 ---\n");
    /* In #if, an identifier that isn't a macro is 0. So a typo such as
     * FEATURE_TELEMTRY silently switches code off. -Wundef warns about it:
     * add -Wundef to the build command and see. */
#if SOME_FLAG_NOBODY_DEFINED
    printf("not compiled\n");
#else
    printf("SOME_FLAG_NOBODY_DEFINED was treated as 0\n");
#endif
    return 0;
}
