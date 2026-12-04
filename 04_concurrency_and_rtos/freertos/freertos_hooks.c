/*
 * freertos_hooks.c - application callbacks the kernel requires, shared by all
 * RTOS lessons: static memory for the idle and timer tasks, the malloc-failed
 * hook and the assert handler. Plus host_end_scheduler(), which lets a lesson
 * stop the scheduler and print its results from main().
 *
 * tools/fetch_freertos.sh compiles this file into libfreertos.a.
 */
#define _POSIX_C_SOURCE 200809L
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>

#include "FreeRTOS.h"
#include "task.h"

void host_assert_failed(const char *file, int line) {
    fprintf(stderr, "configASSERT failed at %s:%d\n", file, line);
    abort();
}

void vApplicationMallocFailedHook(void) {
    fprintf(stderr, "FreeRTOS heap exhausted\n");
    abort();
}

/* With configSUPPORT_STATIC_ALLOCATION the application supplies the memory
 * for the kernel's own tasks, so nothing is taken from the FreeRTOS heap. */
void vApplicationGetIdleTaskMemory(StaticTask_t **tcb, StackType_t **stack,
                                   configSTACK_DEPTH_TYPE *stack_words) {
    static StaticTask_t s_idle_tcb;
    static StackType_t s_idle_stack[configMINIMAL_STACK_SIZE];
    *tcb = &s_idle_tcb;
    *stack = s_idle_stack;
    *stack_words = configMINIMAL_STACK_SIZE;
}

void vApplicationGetTimerTaskMemory(StaticTask_t **tcb, StackType_t **stack,
                                    configSTACK_DEPTH_TYPE *stack_words) {
    static StaticTask_t s_timer_tcb;
    static StackType_t s_timer_stack[configTIMER_TASK_STACK_DEPTH];
    *tcb = &s_timer_tcb;
    *stack = s_timer_stack;
    *stack_words = configTIMER_TASK_STACK_DEPTH;
}

/* POSIX port only (most MCU ports can't end the scheduler at all). After
 * vTaskEndScheduler() the port lets vTaskStartScheduler() return in main(),
 * but the calling task's thread keeps running: if it then returned from its
 * task function, the port would trip its "a task must not return" assert. So
 * the thread sleeps here, with every signal blocked, until main() exits. */
void host_end_scheduler(void) {
    vTaskEndScheduler();
    sigset_t all;
    sigfillset(&all);
    for (;;) {
        sigsuspend(&all);
    }
}

/* LeakSanitizer (part of -fsanitize=address) calls this to read suppressions.
 * The POSIX port gives every task thread a 1-byte marker with malloc and frees
 * it when the thread exits. Task threads still alive when main() returns never
 * exit, so LeakSanitizer can report that byte: it belongs to the kernel, not to
 * the lesson, so only that function is suppressed. */
const char *__lsan_default_suppressions(void);
const char *__lsan_default_suppressions(void) {
    return "leak:prvMarkAsFreeRTOSThread\n";
}
