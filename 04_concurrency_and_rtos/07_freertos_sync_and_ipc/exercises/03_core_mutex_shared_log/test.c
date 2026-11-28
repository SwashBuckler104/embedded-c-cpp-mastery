#include <stdio.h>
#include <string.h>

#include "FreeRTOS.h"
#include "api.h"
#include "emb_test.h"
#include "task.h"

static StaticTask_t s_tcb[4];
static StackType_t s_stack[4][configMINIMAL_STACK_SIZE];
static volatile int s_finished;

static void writer(void *arg) {
    const unsigned id = (unsigned)(uintptr_t)arg;
    char body[32];
    for (unsigned i = 0; i < 10; i++) {
        snprintf(body, sizeof body, "msg%u-%u", id, i);
        (void)log_record(id, body);
    }
    taskENTER_CRITICAL();
    s_finished++;
    taskEXIT_CRITICAL();
    vTaskSuspend(NULL);
}

static void supervisor(void *arg) {
    (void)arg;
    while (s_finished < 3) {
        vTaskDelay(5);
    }
    vTaskEndScheduler();
}

TEST(records_never_interleave) {
    log_init();
    for (uintptr_t id = 1; id <= 3; id++) {
        xTaskCreateStatic(writer, "w", configMINIMAL_STACK_SIZE, (void *)id, (UBaseType_t)id,
                          s_stack[id - 1], &s_tcb[id - 1]);
    }
    xTaskCreateStatic(supervisor, "sup", configMINIMAL_STACK_SIZE, NULL, 1, s_stack[3], &s_tcb[3]);
    vTaskStartScheduler();
    /* every line must be "[N]msgN-K" with the same N twice */
    const char *p = log_text();
    int lines = 0;
    int bad = 0;
    while (*p != '\0') {
        unsigned a = 0;
        unsigned b = 0;
        unsigned k = 0;
        int consumed = 0;
        if (sscanf(p, "[%u]msg%u-%u%n", &a, &b, &k, &consumed) != 3 || a != b || p[consumed] != '\n') {
            bad++;
        }
        const char *nl = strchr(p, '\n');
        if (nl == NULL) {
            bad++;
            break;
        }
        p = nl + 1;
        lines++;
    }
    CHECK_EQ(lines, 30);
    CHECK_EQ(bad, 0);
}
