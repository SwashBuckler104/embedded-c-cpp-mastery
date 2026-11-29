#ifndef BOOTLOADER_JUMP_API_H
#define BOOTLOADER_JUMP_API_H
#include <stdint.h>

typedef struct {
    uint32_t flash_start, flash_end, ram_start, ram_end;
} mem_map_t;

typedef enum { APP_OK, APP_ERASED, APP_BAD_SP, APP_BAD_RESET, APP_BAD_ALIGN } app_status_t;

app_status_t app_validate(const uint32_t *app, uint32_t app_addr, uint32_t num_vectors,
                          const mem_map_t *map);
app_status_t boot_jump(const uint32_t *app, uint32_t app_addr, uint32_t num_vectors,
                       const mem_map_t *map);

/* Hardware hooks, provided by the test (on target: CMSIS intrinsics and register writes). */
void hw_disable_irq(void);
void hw_systick_off(void);
void hw_nvic_clear_all(void);
void hw_set_vtor(uint32_t addr);
void hw_enable_irq(void);
void hw_set_msp(uint32_t sp);
void hw_jump(uint32_t pc);
#endif
