#include <stddef.h>
#include <string.h>

#include "api.h"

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
