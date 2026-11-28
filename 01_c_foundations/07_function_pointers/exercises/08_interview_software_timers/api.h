#ifndef SW_TIMERS_API_H
#define SW_TIMERS_API_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define TIMER_MAX 8
typedef void (*timer_cb_t)(void *ctx);
typedef struct {
    bool active, periodic;
    uint32_t period_ms;
    uint32_t start_ms;
    timer_cb_t cb;
    void *ctx;
} sw_timer_t;
typedef struct {
    sw_timer_t t[TIMER_MAX];
} timer_service_t;
void timers_init(timer_service_t *s);
int timer_start(timer_service_t *s, uint32_t now_ms, uint32_t period_ms, bool periodic,
                timer_cb_t cb, void *ctx);
bool timer_stop(timer_service_t *s, int id);
size_t timers_process(timer_service_t *s, uint32_t now_ms);
#endif
