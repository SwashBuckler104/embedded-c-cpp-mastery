/*
 * conditional_compilation.c - #if selects code at build time: per-target
 * drivers, debug-only checks, feature flags. Prefer #if over #ifdef for
 * flags with values, so a misspelt or missing flag is visible.
 */
#include <stdbool.h>
#include <stdint.h>

#include "emb_test.h"

#ifndef FEATURE_TELEMETRY
#define FEATURE_TELEMETRY 1 /* default; override with -DFEATURE_TELEMETRY=0 */
#endif

#if !defined(__STDC_VERSION__) || __STDC_VERSION__ < 201112L
#error "this code needs C11 or later (_Static_assert, _Alignas)"
#endif

/* Detect the target the way real firmware does. */
#if defined(__ARM_ARCH)
#define TARGET_NAME "arm"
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

TEST(feature_flags_and_target_detection) {
    CHECK_EQ(telemetry_frames(), 1);
    CHECK(TARGET_NAME[0] != '\0');
#if defined(__GNUC__)
    CHECK(__GNUC__ >= 4); /* Clang defines __GNUC__ too, for compatibility */
#endif
}

TEST(undefined_identifiers_are_zero_in_if) {
    /* In #if, an identifier that isn't a macro evaluates to 0, so a typo such
     * as FEATURE_TELEMTRY silently disables code. GCC/Clang -Wundef warns. */
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wundef"
#if SOME_FLAG_NOBODY_DEFINED
    CHECK(false);
#endif
#pragma GCC diagnostic pop
    CHECK(true);
}
