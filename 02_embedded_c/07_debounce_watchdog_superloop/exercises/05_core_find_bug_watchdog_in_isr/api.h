#ifndef WDG_ISR_API_H
#define WDG_ISR_API_H
void hw_watchdog_kick(void); /* provided by the test */
void tick_isr(void);
void main_loop_iteration(void);
#endif
