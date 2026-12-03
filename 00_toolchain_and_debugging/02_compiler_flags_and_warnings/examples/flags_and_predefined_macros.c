/*
 * flags_and_predefined_macros.c - command-line flags become macros your code can test
 *
 * -O2 makes the compiler define __OPTIMIZE__, -DNDEBUG switches assert() off,
 * and -DBOARD_REV=3 is like writing "#define BOARD_REV 3" at the top of the
 * file. Firmware uses this to build one source tree for several boards.
 *
 * Build and run (note the extra flags):
 *   gcc -std=c17 -Wall -Wextra -g -O2 -DNDEBUG -DBOARD_REV=3 flags_and_predefined_macros.c -o flags_and_predefined_macros && ./flags_and_predefined_macros
 *
 * EMB-EXTRA-FLAGS: -O2 -DNDEBUG -DBOARD_REV=3
 *
 * Try it again without -O2 -DNDEBUG and compare the output. To list every
 * macro the compiler predefines:
 *   gcc -dM -E -x c /dev/null | sort
 *   gcc -O2 -dM -E -x c /dev/null | grep OPTIMIZE
 */
#include <assert.h>
#include <stdio.h>

static int g_checks;

/* Only called inside assert(). With -DNDEBUG the call disappears, so the
 * compiler would warn that this function is unused: the attribute says that's fine. */
__attribute__((unused)) static int count_check(void) {
    return ++g_checks;
}

int main(void) {
    printf("--- 1. The optimisation level is visible ---\n");
#ifdef __OPTIMIZE__
    printf("__OPTIMIZE__ is defined (built with -O1 or higher)\n");
#else
    printf("__OPTIMIZE__ is not defined (built with -O0)\n");
#endif

    printf("\n--- 2. -DNDEBUG removes asserts, side effects included ---\n");
    assert(count_check() > 0); /* with -DNDEBUG this whole line disappears */
    printf("g_checks = %d   (1 without -DNDEBUG, 0 with it)\n", g_checks);

    printf("\n--- 3. -D defines your own macros ---\n");
#ifdef BOARD_REV
    printf("BOARD_REV = %d\n", BOARD_REV);
#else
    printf("BOARD_REV is not defined (add -DBOARD_REV=3)\n");
#endif
    printf("__STDC_VERSION__ = %ldL   (-std=c17 gives 201710L)\n", (long)__STDC_VERSION__);
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. The optimisation level is visible ---
 *   __OPTIMIZE__ is defined (built with -O1 or higher)
 *
 *   --- 2. -DNDEBUG removes asserts, side effects included ---
 *   g_checks = 0   (1 without -DNDEBUG, 0 with it)
 *
 *   --- 3. -D defines your own macros ---
 *   BOARD_REV = 3
 *   __STDC_VERSION__ = 201710L   (-std=c17 gives 201710L)
 */
