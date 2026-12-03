/*
 * Solution 03 - A parameter registry generated with X-macros
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/*      name            default  min     max     */
#define PARAM_LIST(X)                          \
    X(LOOP_RATE_HZ, 400, 50, 1000)             \
    X(MAX_TILT_CDEG, 3000, 500, 4500)          \
    X(BATT_LOW_MV, 14000, 9000, 16800)         \
    X(RTL_ALT_CM, 3000, 500, 12000)            \
    X(GEOFENCE_M, 150, 10, 2000)

typedef enum {
#define PARAM_AS_ENUM(name, def, lo, hi) PARAM_##name,
    PARAM_LIST(PARAM_AS_ENUM)
#undef PARAM_AS_ENUM
    PARAM_COUNT
} param_id_t;

typedef struct {
    int32_t value[PARAM_COUNT];
} param_store_t;

/* ===================== SOLUTION ===================== */

static const char *const kNames[] = {
#define AS_NAME(name, def, lo, hi) #name,
    PARAM_LIST(AS_NAME)
#undef AS_NAME
};

static const struct {
    int32_t def, lo, hi;
} kLimits[] = {
#define AS_LIMITS(name, def, lo, hi) {def, lo, hi},
    PARAM_LIST(AS_LIMITS)
#undef AS_LIMITS
};

_Static_assert(sizeof kNames / sizeof kNames[0] == PARAM_COUNT, "one name per parameter");
_Static_assert(sizeof kLimits / sizeof kLimits[0] == PARAM_COUNT, "one limit per parameter");

static bool valid(param_id_t id) { return (unsigned)id < PARAM_COUNT; }

void params_reset(param_store_t *s) {
    for (size_t i = 0; i < PARAM_COUNT; i++) {
        s->value[i] = kLimits[i].def;
    }
}

const char *param_name(param_id_t id) { return valid(id) ? kNames[id] : NULL; }

bool param_find(const char *name, param_id_t *id) {
    for (size_t i = 0; i < PARAM_COUNT; i++) {
        if (strcmp(kNames[i], name) == 0) {
            *id = (param_id_t)i;
            return true;
        }
    }
    return false;
}

bool param_set(param_store_t *s, param_id_t id, int32_t v) {
    if (!valid(id) || v < kLimits[id].lo || v > kLimits[id].hi) {
        return false;
    }
    s->value[id] = v;
    return true;
}

int32_t param_get(const param_store_t *s, param_id_t id) {
    return valid(id) ? s->value[id] : INT32_MIN;
}

/* ============ CHECKS (same as exercise.c) ============ */

static int failures = 0;

static int check(int ok, int line) {
    if (!ok) {
        printf("      line %d: check failed\n", line);
        failures++;
    }
    return ok;
}

static int check_eq(uintmax_t got, uintmax_t want, int line) {
    if (got != want) {
        printf("      line %d: got %jd, expected %jd\n", line, (intmax_t)got, (intmax_t)want);
        failures++;
        return 0;
    }
    return 1;
}

static int check_str(const char *got, const char *want, int line) {
    if (got == NULL || want == NULL || strcmp(got, want) != 0) {
        printf("      line %d: got \"%s\", expected \"%s\"\n", line, got ? got : "(null)",
               want ? want : "(null)");
        failures++;
        return 0;
    }
    return 1;
}

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

/* The checks's own expansion of the list: what every table must agree with. */
static const struct {
    const char *name;
    int32_t def, lo, hi;
} kExpect[] = {
#define T_ROW(name, def, lo, hi) {#name, def, lo, hi},
    PARAM_LIST(T_ROW)
#undef T_ROW
};

static void test_names_cover_every_parameter(void) {
    for (size_t i = 0; i < PARAM_COUNT; i++) {
        const char *n = param_name((param_id_t)i);
        if (!check(n != NULL, __LINE__)) return;
        check_str(n, kExpect[i].name, __LINE__);
        param_id_t id = PARAM_COUNT;
        check(param_find(kExpect[i].name, &id), __LINE__);
        check_eq((uintmax_t)id, (uintmax_t)i, __LINE__);
    }
    check(param_name(PARAM_COUNT) == NULL, __LINE__);
    param_id_t id;
    check(!param_find("LOOP_RATE", &id), __LINE__); /* exact match only */
}

static void test_reset_loads_defaults(void) {
    param_store_t s;
    memset(&s, 0xA5, sizeof s);
    params_reset(&s);
    for (size_t i = 0; i < PARAM_COUNT; i++) {
        check_eq((uintmax_t)param_get(&s, (param_id_t)i), (uintmax_t)kExpect[i].def, __LINE__);
    }
    check_eq((uintmax_t)param_get(&s, PARAM_BATT_LOW_MV), 14000, __LINE__);
}

static void test_set_enforces_limits(void) {
    param_store_t s;
    params_reset(&s);
    check(param_set(&s, PARAM_GEOFENCE_M, 10), __LINE__);
    check(param_set(&s, PARAM_GEOFENCE_M, 2000), __LINE__);
    check(!param_set(&s, PARAM_GEOFENCE_M, 2001), __LINE__);
    check(!param_set(&s, PARAM_GEOFENCE_M, 9), __LINE__);
    check_eq((uintmax_t)param_get(&s, PARAM_GEOFENCE_M), 2000, __LINE__);
    for (size_t i = 0; i < PARAM_COUNT; i++) {
        check(param_set(&s, (param_id_t)i, kExpect[i].lo), __LINE__);
        check(param_set(&s, (param_id_t)i, kExpect[i].hi), __LINE__);
        check(!param_set(&s, (param_id_t)i, kExpect[i].hi + 1), __LINE__);
    }
    check(!param_set(&s, (param_id_t)99, 1), __LINE__);
    check_eq((uintmax_t)param_get(&s, (param_id_t)99), (uintmax_t)INT32_MIN, __LINE__);
}

int main(void) {
    run("names cover every parameter", test_names_cover_every_parameter);
    run("reset loads defaults", test_reset_loads_defaults);
    run("set enforces limits", test_set_enforces_limits);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
