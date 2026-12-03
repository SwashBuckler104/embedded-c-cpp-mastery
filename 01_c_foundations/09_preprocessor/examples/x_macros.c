/*
 * x_macros.c - one list, and the enum and every table generated from it
 *
 * An "X macro" keeps one list of entries. Each use of the list defines X to
 * pick out what it needs: the enum, a name table, default values, limits.
 * Adding a parameter is one line, and the tables can never drift out of sync
 * with the enum.
 *
 * To see the generated code, run:  gcc -E x_macros.c | tail -30
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g x_macros.c -o x_macros && ./x_macros
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/*      name           default  min   max */
#define PARAM_LIST(X)                     \
    X(LOOP_RATE_HZ,    400,     50,   1000) \
    X(MAX_TILT_CDEG,   3000,    500,  4500) \
    X(BATT_LOW_MV,     14000,   9000, 16800)

typedef enum {
#define AS_ENUM(name, def, lo, hi) PARAM_##name,
    PARAM_LIST(AS_ENUM)
#undef AS_ENUM
    PARAM_COUNT
} param_id_t;

static const char *const kParamNames[] = {
#define AS_NAME(name, def, lo, hi) #name,
    PARAM_LIST(AS_NAME)
#undef AS_NAME
};

static const struct {
    int32_t def, lo, hi;
} kParamLimits[] = {
#define AS_LIMITS(name, def, lo, hi) {def, lo, hi},
    PARAM_LIST(AS_LIMITS)
#undef AS_LIMITS
};

_Static_assert(sizeof kParamNames / sizeof kParamNames[0] == PARAM_COUNT, "names in sync");

int main(void) {
    printf("%d parameters:\n", PARAM_COUNT);
    for (int id = 0; id < PARAM_COUNT; id++) {
        printf("  %-14s default %5d, range %4d..%d\n", kParamNames[id], (int)kParamLimits[id].def,
               (int)kParamLimits[id].lo, (int)kParamLimits[id].hi);
    }
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   3 parameters:
 *     LOOP_RATE_HZ   default   400, range   50..1000
 *     MAX_TILT_CDEG  default  3000, range  500..4500
 *     BATT_LOW_MV    default 14000, range 9000..16800
 */
