#ifndef PARAMS_XMACRO_API_H
#define PARAMS_XMACRO_API_H
#include <stdbool.h>
#include <stdint.h>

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

void params_reset(param_store_t *s);
const char *param_name(param_id_t id);
bool param_find(const char *name, param_id_t *id);
bool param_set(param_store_t *s, param_id_t id, int32_t v);
int32_t param_get(const param_store_t *s, param_id_t id);
#endif
