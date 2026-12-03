/*
 * warnings_find_bugs.c - six real bugs, each one caught by a compiler warning
 *
 * Every function below compiles and runs, but does the wrong thing. Build it
 * with the warning flags and read what the compiler says: each warning points
 * at exactly one of the bugs. Then run it and see the wrong results.
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -Wshadow -Wconversion -g warnings_find_bugs.c -o warnings_find_bugs && ./warnings_find_bugs
 *
 * EMB-EXTRA-FLAGS: -Wshadow -Wconversion -Wimplicit-fallthrough
 *
 * Expected warning: -Wshadow
 * Expected warning: -Wconversion
 * Expected warning: -Wsign-compare
 * Expected warning: -Wimplicit-fallthrough
 * Expected warning: -Wparentheses
 *
 * -Wshadow and -Wconversion are NOT part of -Wall or -Wextra: you have to ask
 * for them. This course checks all its code with
 *   -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion -Werror
 * so bugs like these cannot slip in.
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* Bug 1 (-Wshadow): "declaration of 'total' shadows a previous local".
 * Meant "total += p[i]", but this declares a NEW variable inside the loop. */
static uint32_t sum_shadowed(const uint8_t *p, size_t n) {
    uint32_t total = 0;
    for (size_t i = 0; i < n; i++) {
        uint32_t total = p[i];
        (void)total;
    }
    return total; /* the outer total never changed */
}

/* Bug 2 (-Wconversion): "conversion from 'size_t' to 'uint8_t' may change value".
 * A 299-character string doesn't fit in 8 bits. */
static void length_truncated(void) {
    char name[300];
    memset(name, 'x', sizeof name - 1);
    name[sizeof name - 1] = '\0';
    uint8_t len = strlen(name);
    printf("uint8_t len = %u   (real length 299, so 299 - 256 = 43)\n", (unsigned)len);
}

/* Bug 3 (-Wsign-compare): "comparison of integer expressions of different signedness".
 * -1 (an error code) is converted to a huge unsigned number, so it looks like
 * "plenty of room". */
static int enough_room(int remaining, size_t needed) {
    return remaining >= needed;
}

/* Bug 4 (-Wimplicit-fallthrough): "this statement may fall through".
 * Missing break: mode 0 also adds mode 1's power. */
static int mode_power_mw(int mode) {
    int mw = 0;
    switch (mode) {
    case 0:
        mw = 10;
    case 1:
        mw += 500;
        break;
    default:
        break;
    }
    return mw;
}

/* Bug 5 (-Wparentheses): "suggest parentheses around assignment used as truth value".
 * "=" assigns, "==" compares. This sets fault to 0, and the branch never runs. */
static int check_fault(int fault) {
    if (fault = 0) {
        return 1;
    }
    return 0;
}

/* Not a bug, but worth knowing (-Wdouble-promotion, also not in -Wall/-Wextra):
 * on a Cortex-M4F the FPU is single precision only. x * 2.0 would convert x
 * to double and call a slow software routine. The f suffix keeps it float. */
static float twice(float x) {
    return x * 2.0f;
}

int main(void) {
    const uint8_t data[] = {1, 2, 3};
    printf("1. sum_shadowed({1,2,3})  = %u   (should be 6)\n", (unsigned)sum_shadowed(data, 3));
    printf("2. ");
    length_truncated();
    printf("3. enough_room(-1, 16)    = %d   (should be 0: -1 is an error code)\n",
           enough_room(-1, 16));
    printf("4. mode_power_mw(0)       = %d (should be 10)\n", mode_power_mw(0));
    printf("5. check_fault(1)         = %d   (should be 1)\n", check_fault(1));
    printf("6. twice(1.5f)            = %.1f (correct: stays in float)\n", (double)twice(1.5f));
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   1. sum_shadowed({1,2,3})  = 0   (should be 6)
 *   2. uint8_t len = 43   (real length 299, so 299 - 256 = 43)
 *   3. enough_room(-1, 16)    = 1   (should be 0: -1 is an error code)
 *   4. mode_power_mw(0)       = 510 (should be 10)
 *   5. check_fault(1)         = 0   (should be 1)
 *   6. twice(1.5f)            = 3.0 (correct: stays in float)
 */
