#include <stdio.h>
#include <string.h>

#include "FreeRTOS.h"
#include "api.h"
#include "semphr.h"
#include "task.h"

static char s_buf[2048];
static size_t s_len;
static StaticSemaphore_t s_mutex_buf;
static SemaphoreHandle_t s_mutex;

static void append(const char *s) {
    const size_t n = strlen(s);
    if (s_len + n < sizeof s_buf) {
        memcpy(&s_buf[s_len], s, n);
        s_len += n;
        s_buf[s_len] = '\0';
    }
}

void log_init(void) {
    s_len = 0;
    s_buf[0] = '\0';
    s_mutex = xSemaphoreCreateMutexStatic(&s_mutex_buf);
}

bool log_record(unsigned id, const char *body) {
    if (xSemaphoreTake(s_mutex, pdMS_TO_TICKS(50)) != pdTRUE) {
        return false; /* couldn't get the log in time: drop the record, don't block forever */
    }
    char head[16];
    snprintf(head, sizeof head, "[%u]", id);
    append(head);
    vTaskDelay(1); /* keep: forces preemption mid-record */
    append(body);
    append("\n");
    xSemaphoreGive(s_mutex);
    return true;
}

const char *log_text(void) { return s_buf; }
