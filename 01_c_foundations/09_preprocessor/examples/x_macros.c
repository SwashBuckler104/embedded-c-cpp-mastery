/*
 * x_macros.c - keep one list and generate everything from it: the enum, a
 * name table, default values, range limits. Adding a parameter is one line,
 * and the tables can never drift out of sync with the enum.
 */
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "emb_test.h"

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

TEST(tables_generated_from_one_list) {
    CHECK_EQ(PARAM_COUNT, 3);
    CHECK_STR(kParamNames[PARAM_MAX_TILT_CDEG], "MAX_TILT_CDEG");
    CHECK_EQ(kParamLimits[PARAM_BATT_LOW_MV].def, 14000);
    CHECK_EQ(kParamLimits[PARAM_LOOP_RATE_HZ].hi, 1000);
}
