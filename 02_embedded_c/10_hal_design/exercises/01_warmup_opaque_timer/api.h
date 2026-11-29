#ifndef OPAQUE_TIMER_API_H
#define OPAQUE_TIMER_API_H
#include <stdint.h>

#define SWTIMER_POOL 4u

typedef struct swtimer swtimer_t;
typedef void (*swtimer_cb_t)(void *ctx);

swtimer_t *swtimer_create(uint32_t period_ms, swtimer_cb_t cb, void *ctx);
int swtimer_destroy(swtimer_t *t);
void swtimer_advance(uint32_t elapsed_ms);
unsigned swtimer_live_count(void);
#endif
