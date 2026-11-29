#include "api.h"

static uint32_t vtor_alignment(uint32_t num_vectors) {
    const uint64_t size = 4ull * num_vectors;
    uint64_t align = 128u;
    while (align < size) {
        align <<= 1;
    }
    return (uint32_t)align;
}

app_status_t app_validate(const uint32_t *app, uint32_t app_addr, uint32_t num_vectors,
                          const mem_map_t *map) {
    const uint32_t sp = app[0];
    const uint32_t reset = app[1];
    if (sp == 0xFFFFFFFFu) {
        return APP_ERASED;
    }
    if (sp <= map->ram_start || sp > map->ram_end || (sp & 7u) != 0u) {
        return APP_BAD_SP;
    }
    const uint64_t code_start = (uint64_t)app_addr + 4ull * num_vectors;
    const uint32_t target = reset & ~1u;
    if ((reset & 1u) == 0u || target < code_start || target >= map->flash_end) {
        return APP_BAD_RESET;
    }
    if ((app_addr & (vtor_alignment(num_vectors) - 1u)) != 0u) {
        return APP_BAD_ALIGN;
    }
    return APP_OK;
}

app_status_t boot_jump(const uint32_t *app, uint32_t app_addr, uint32_t num_vectors,
                       const mem_map_t *map) {
    const app_status_t st = app_validate(app, app_addr, num_vectors, map);
    if (st != APP_OK) {
        return st;
    }
    hw_disable_irq();
    hw_systick_off();
    hw_nvic_clear_all();
    hw_set_vtor(app_addr);
    hw_enable_irq();
    hw_set_msp(app[0]);
    hw_jump(app[1]);
    return APP_OK;
}
