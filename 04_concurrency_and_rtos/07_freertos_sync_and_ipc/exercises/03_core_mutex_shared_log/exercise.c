/*
 * Exercise 03 - core (20 min) - Protect a shared log with a mutex
 *
 * Three tasks at different priorities write multi-part log records into one shared buffer. A
 * record is written in pieces ("[id]", a pause, then the body and a newline), so preemption in
 * the middle interleaves records. Make log_record atomic with respect to other tasks, using a
 * FreeRTOS mutex with a timeout.
 *
 *     void log_init(void);                                   // create the mutex statically
 *     // Append "[<id>]<body>\n". false if the lock wasn't obtained within 50 ticks,
 *     // or the buffer is full.
 *     bool log_record(unsigned id, const char *body);
 *     const char *log_text(void);
 *
 * The checks test that every line in the final buffer is a well-formed record.
 *
 * RULES
 *   - xSemaphoreCreateMutexStatic, xSemaphoreTake(m, pdMS_TO_TICKS(50)) and xSemaphoreGive. Give
 *     on every path once taken.
 *   - Keep the provided vTaskDelay(1) inside the record. It's there to force preemption, and
 *     holding a mutex across a blocking call is allowed (a critical section isn't).
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -I../../../freertos/build/include exercise.c ../../../freertos/build/libfreertos.a -pthread -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "FreeRTOS.h"
#include "semphr.h"
#include "task.h"

/* ===================== YOUR CODE ===================== */

static char s_buf[2048];
static size_t s_len;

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
    /* TODO: create the mutex */
}

bool log_record(unsigned id, const char *body) {
    /* TODO: take the mutex (50-tick timeout) around the whole record */
    char head[16];
    snprintf(head, sizeof head, "[%u]", id);
    append(head);
    vTaskDelay(1); /* keep: forces preemption mid-record */
    append(body);
    append("\n");
    return true;
}

const char *log_text(void) { return s_buf; }

/* ============ CHECKS (no need to edit below) ============ */

static int failures = 0;

static int check_eq(uintmax_t got, uintmax_t want, int line) {
    if (got != want) {
        printf("      line %d: got %jd, expected %jd\n", line, (intmax_t)got, (intmax_t)want);
        failures++;
        return 0;
    }
    return 1;
}

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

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
    host_end_scheduler();
}

static void test_records_never_interleave(void) {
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
        const int fields = sscanf(p, "[%u]msg%u-%u%n", &a, &b, &k, &consumed);
        if (fields != 3 || a != b || p[consumed] != '\n') {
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
    check_eq((uintmax_t)lines, 30, __LINE__);
    check_eq((uintmax_t)bad, 0, __LINE__);
}

int main(void) {
    run("records never interleave", test_records_never_interleave);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Why not taskENTER_CRITICAL()? It disables interrupts (or the scheduler), and you must not
 *    block (vTaskDelay) inside it. Mutexes are for longer, possibly blocking sections.
 *
 * 2. Check the take result. On timeout, return false without touching the buffer.
 *
 * 3. A recursive mutex (xSemaphoreCreateRecursiveMutexStatic) would let log_record call itself
 *    while holding the lock. A normal mutex would deadlock in that case.
 */
