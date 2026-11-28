#ifndef ISR_EVENTS_API_H
#define ISR_EVENTS_API_H
#include <stdint.h>
typedef struct {
    uint32_t (*irq_save)(void);
    void (*irq_restore)(uint32_t state);
} irq_ops_t;
void events_init(const irq_ops_t *ops);
void events_post_from_isr(uint32_t n);
uint32_t events_take(void);
#endif
