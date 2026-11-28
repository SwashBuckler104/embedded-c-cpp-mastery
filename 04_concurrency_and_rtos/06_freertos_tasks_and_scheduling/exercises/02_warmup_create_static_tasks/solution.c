#include "FreeRTOS.h"
#include "api.h"
#include "task.h"

volatile uint32_t g_total;
volatile uint32_t g_finished;

static StaticTask_t s_tcb[NUM_WORKERS];
static StackType_t s_stack[NUM_WORKERS][configMINIMAL_STACK_SIZE];

static void worker(void *pv) {
    const uint32_t id = (uint32_t)(uintptr_t)pv;
    for (int i = 0; i < ITERATIONS; i++) {
        taskENTER_CRITICAL(); /* preemption by a higher-priority worker can't split this */
        g_total += id;
        taskEXIT_CRITICAL();
        taskYIELD();
    }
    taskENTER_CRITICAL();
    g_finished++;
    taskEXIT_CRITICAL();
    vTaskDelete(NULL); /* a task function must never return */
}

int create_workers(void) {
    static const char *const kNames[NUM_WORKERS] = {"w1", "w2", "w3"};
    int created = 0;
    for (uint32_t i = 0; i < NUM_WORKERS; i++) {
        const TaskHandle_t h =
            xTaskCreateStatic(worker, kNames[i], configMINIMAL_STACK_SIZE, (void *)(uintptr_t)(i + 1u),
                              (UBaseType_t)(i + 1u), s_stack[i], &s_tcb[i]);
        created += (h != NULL);
    }
    return created;
}
