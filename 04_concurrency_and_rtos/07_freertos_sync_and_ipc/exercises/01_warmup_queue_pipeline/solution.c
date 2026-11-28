#include <stdint.h>

#include "api.h"
#include "task.h"

static StaticQueue_t s_qa_buf, s_qb_buf;
static uint8_t s_qa_storage[PIPE_DEPTH * sizeof(int32_t)];
static uint8_t s_qb_storage[PIPE_DEPTH * sizeof(int32_t)];
static QueueHandle_t s_qa, s_qb;
static StaticTask_t s_tcb;
static StackType_t s_stack[configMINIMAL_STACK_SIZE];

static void filter_task(void *arg) {
    (void)arg;
    for (;;) {
        int32_t v;
        xQueueReceive(s_qa, &v, portMAX_DELAY);
        v = v * 2 + 1;
        xQueueSend(s_qb, &v, portMAX_DELAY);
    }
}

bool pipeline_create(void) {
    s_qa = xQueueCreateStatic(PIPE_DEPTH, sizeof(int32_t), s_qa_storage, &s_qa_buf);
    s_qb = xQueueCreateStatic(PIPE_DEPTH, sizeof(int32_t), s_qb_storage, &s_qb_buf);
    if (s_qa == NULL || s_qb == NULL) {
        return false;
    }
    return xTaskCreateStatic(filter_task, "filter", configMINIMAL_STACK_SIZE, NULL, 2, s_stack,
                             &s_tcb) != NULL;
}

QueueHandle_t pipeline_input(void) { return s_qa; }

QueueHandle_t pipeline_output(void) { return s_qb; }
