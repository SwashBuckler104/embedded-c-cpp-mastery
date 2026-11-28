#ifndef WO_PORT_API_H
#define WO_PORT_API_H
#include <stdint.h>
typedef struct {
    volatile uint32_t *reg;
    uint32_t shadow;
} wo_port_t;
void wo_port_init(wo_port_t *p, volatile uint32_t *reg, uint32_t initial);
void wo_port_set(wo_port_t *p, uint32_t mask);
void wo_port_clear(wo_port_t *p, uint32_t mask);
void wo_port_toggle(wo_port_t *p, uint32_t mask);
void wo_port_write_field(wo_port_t *p, uint32_t mask, uint32_t value);
uint32_t wo_port_get(const wo_port_t *p);
#endif
