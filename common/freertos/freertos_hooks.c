/*
 * freertos_hooks.c - application callbacks the kernel requires, shared by all
 * RTOS lessons: static memory for the idle and timer tasks, the malloc-failed
 * hook and the assert handler.
 */
#include <stdio.h>
#include <stdlib.h>

#include "FreeRTOS.h"
#include "task.h"

void emb_freertos_assert_failed(const char *file, int line) {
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
