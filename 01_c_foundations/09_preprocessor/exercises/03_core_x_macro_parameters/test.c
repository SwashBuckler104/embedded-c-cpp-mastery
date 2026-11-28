#include <stddef.h>
#include <string.h>

#include "api.h"
#include "emb_test.h"

/* The test's own expansion of the list: what every table must agree with. */
static const struct {
    const char *name;
    int32_t def, lo, hi;
} kExpect[] = {
#define T_ROW(name, def, lo, hi) {#name, def, lo, hi},
    PARAM_LIST(T_ROW)
#undef T_ROW
};

TEST(names_cover_every_parameter) {
    for (size_t i = 0; i < PARAM_COUNT; i++) {
        const char *n = param_name((param_id_t)i);
        REQUIRE(n != NULL);
        CHECK_STR(n, kExpect[i].name);
        param_id_t id = PARAM_COUNT;
        CHECK(param_find(kExpect[i].name, &id));
        CHECK_EQ(id, i);
    }
    CHECK(param_name(PARAM_COUNT) == NULL);
    param_id_t id;
    CHECK(!param_find("LOOP_RATE", &id)); /* exact match only */
}

TEST(reset_loads_defaults) {
    param_store_t s;
    memset(&s, 0xA5, sizeof s);
    params_reset(&s);
    for (size_t i = 0; i < PARAM_COUNT; i++) {
        CHECK_EQ(param_get(&s, (param_id_t)i), kExpect[i].def);
    }
    CHECK_EQ(param_get(&s, PARAM_BATT_LOW_MV), 14000);
}

TEST(set_enforces_limits) {
    param_store_t s;
    params_reset(&s);
    CHECK(param_set(&s, PARAM_GEOFENCE_M, 10));
    CHECK(param_set(&s, PARAM_GEOFENCE_M, 2000));
    CHECK(!param_set(&s, PARAM_GEOFENCE_M, 2001));
    CHECK(!param_set(&s, PARAM_GEOFENCE_M, 9));
    CHECK_EQ(param_get(&s, PARAM_GEOFENCE_M), 2000);
    for (size_t i = 0; i < PARAM_COUNT; i++) {
        CHECK(param_set(&s, (param_id_t)i, kExpect[i].lo));
        CHECK(param_set(&s, (param_id_t)i, kExpect[i].hi));
        CHECK(!param_set(&s, (param_id_t)i, kExpect[i].hi + 1));
    }
    CHECK(!param_set(&s, (param_id_t)99, 1));
    CHECK_EQ(param_get(&s, (param_id_t)99), INT32_MIN);
}
