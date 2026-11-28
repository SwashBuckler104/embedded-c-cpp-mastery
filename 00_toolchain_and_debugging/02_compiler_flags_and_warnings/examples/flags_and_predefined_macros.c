/*
 * flags_and_predefined_macros.c - command-line flags become predefined
 * macros that code can test. This file is compiled with extra flags:
 *
 * EMB-COMPILE-OPTIONS: -O2 -DNDEBUG -DBOARD_REV=3
 *
 * Try:  gcc -dM -E -x c /dev/null | sort        (every predefined macro)
 *       gcc -O2 -dM -E -x c /dev/null | grep OPTIMIZE
 */
#include <assert.h>
#include <stdbool.h>

#include "emb_test.h"

TEST(optimisation_level_is_visible) {
#ifdef __OPTIMIZE__
    bool optimised = true; /* -O1 and above define __OPTIMIZE__ */
#else
    bool optimised = false;
#endif
    CHECK(optimised);
}

static int g_checks;
/* Only called inside assert(), so with -DNDEBUG it is unused, and GCC/Clang
 * say so (-Wunused-function). That is itself a hint the call vanished. */
__attribute__((unused)) static int count_check(void) { return ++g_checks; }

TEST(ndebug_removes_asserts_and_their_side_effects) {
    g_checks = 0;
    assert(count_check() > 0); /* with -DNDEBUG this whole line disappears */
    CHECK_EQ(g_checks, 0);
}

TEST(user_defines_and_language_version) {
    CHECK_EQ(BOARD_REV, 3);
    CHECK(__STDC_VERSION__ == 201710L); /* -std=c17 */
#if defined(__clang__)
    CHECK(__clang_major__ >= 10);
#elif defined(__GNUC__)
    CHECK(__GNUC__ >= 9);
#endif
}
