#include <stddef.h>
#include <string.h>

#include "api.h"

/* TODO: generate the name and limit tables from PARAM_LIST, then use them. */

void params_reset(param_store_t *s) { memset(s, 0, sizeof *s); }

const char *param_name(param_id_t id) {
    (void)id;
    return NULL;
}

bool param_find(const char *name, param_id_t *id) {
    (void)name;
    (void)id;
    return false;
}

bool param_set(param_store_t *s, param_id_t id, int32_t v) {
    (void)s;
    (void)id;
    (void)v;
    return false;
}

int32_t param_get(const param_store_t *s, param_id_t id) {
    (void)s;
    (void)id;
    return INT32_MIN;
}
