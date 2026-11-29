#include "api.h"

app_status_t app_validate(const uint32_t *app, uint32_t app_addr, uint32_t num_vectors,
                          const mem_map_t *map) {
    /* TODO */
    (void)app_addr;
    (void)num_vectors;
    (void)map;
    return app[0] == 0xFFFFFFFFu ? APP_ERASED : APP_OK;
}

app_status_t boot_jump(const uint32_t *app, uint32_t app_addr, uint32_t num_vectors,
                       const mem_map_t *map) {
    /* TODO */
    app_status_t st = app_validate(app, app_addr, num_vectors, map);
    hw_set_msp(app[0]);
    hw_jump(app[1]);
    return st;
}
