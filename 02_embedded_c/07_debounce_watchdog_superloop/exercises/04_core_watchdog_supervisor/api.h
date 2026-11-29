#ifndef WDG_SUP_API_H
#define WDG_SUP_API_H
#include <stdbool.h>
#include <stdint.h>
#define WDG_MAX_TASKS 8
typedef struct {
    uint32_t max_period_ms;
    uint32_t last_checkin;
    bool used;
} wdg_task_t;
typedef struct {
    wdg_task_t task[WDG_MAX_TASKS];
    bool failed;
    int culprit; /* -1 while healthy */
} wdg_sup_t;
void hw_watchdog_kick(void); /* provided by the test */
void wdg_init(wdg_sup_t *s);
int wdg_register(wdg_sup_t *s, uint32_t max_period_ms, uint32_t now_ms);
void wdg_checkin(wdg_sup_t *s, int id, uint32_t now_ms);
bool wdg_service(wdg_sup_t *s, uint32_t now_ms);
#endif
