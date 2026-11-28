#include "api.h"
#include "semphr.h"

static StaticSemaphore_t s_sem_buf;
static SemaphoreHandle_t s_sem;

void signal_init(void) { s_sem = xSemaphoreCreateBinaryStatic(&s_sem_buf); /* starts empty */ }

void button_isr(void) {
    BaseType_t woken = pdFALSE;
    xSemaphoreGiveFromISR(s_sem, &woken); /* never blocks; saturates at 1 */
    portYIELD_FROM_ISR(woken);            /* switch to the handler on exit if it outranks us */
}

bool wait_for_button(TickType_t timeout) { return xSemaphoreTake(s_sem, timeout) == pdTRUE; }
