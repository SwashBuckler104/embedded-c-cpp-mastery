#ifndef NVIC_SIM_API_H
#define NVIC_SIM_API_H
#include <stdint.h>
#define NIRQ 32
typedef struct {
    uint8_t prio[NIRQ];
    uint32_t enabled, pending, active;
    uint32_t prigroup;
    uint32_t bits;
} nvic_t;
void nvic_set_pending(nvic_t *n, unsigned irq);
int nvic_next(const nvic_t *n);
void nvic_enter(nvic_t *n, unsigned irq);
void nvic_exit(nvic_t *n, unsigned irq);
#endif
