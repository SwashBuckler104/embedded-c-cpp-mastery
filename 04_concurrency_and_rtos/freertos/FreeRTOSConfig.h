/*
 * FreeRTOSConfig.h - shared kernel configuration for the module 04 RTOS lessons
 * (FreeRTOS POSIX/Linux port). Values are chosen to look like a typical
 * Cortex-M project where that makes sense; host-only differences are noted.
 */
#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

/* ---- Scheduler --------------------------------------------------------- */
#define configUSE_PREEMPTION                    1
#define configUSE_TIME_SLICING                  1
#define configUSE_PORT_OPTIMISED_TASK_SELECTION 0
#define configUSE_TICKLESS_IDLE                 0
#define configTICK_RATE_HZ                      1000 /* 1 tick = 1 ms */
#define configMAX_PRIORITIES                    8
/* Host note: on the POSIX port every task runs on its own pthread with a
 * normal OS stack. The FreeRTOS "stack" only stores bookkeeping, so stack
 * sizes and high-water marks are not meaningful here (they are on an MCU). */
#define configMINIMAL_STACK_SIZE                256
#define configMAX_TASK_NAME_LEN                 16
#define configTICK_TYPE_WIDTH_IN_BITS           TICK_TYPE_WIDTH_32_BITS
#define configIDLE_SHOULD_YIELD                 1
#define configTASK_NOTIFICATION_ARRAY_ENTRIES   1

/* ---- Memory ------------------------------------------------------------ */
#define configSUPPORT_STATIC_ALLOCATION         1
#define configSUPPORT_DYNAMIC_ALLOCATION        1
#define configTOTAL_HEAP_SIZE                   (256U * 1024U)
#define configAPPLICATION_ALLOCATED_HEAP        0

/* ---- Synchronisation primitives ---------------------------------------- */
#define configUSE_MUTEXES                       1
#define configUSE_RECURSIVE_MUTEXES             1
#define configUSE_COUNTING_SEMAPHORES           1
#define configUSE_TASK_NOTIFICATIONS            1
#define configUSE_QUEUE_SETS                    0
#define configQUEUE_REGISTRY_SIZE               8
#define configUSE_EVENT_GROUPS                  1
#define configUSE_STREAM_BUFFERS                1

/* ---- Software timers --------------------------------------------------- */
#define configUSE_TIMERS                        1
#define configTIMER_TASK_PRIORITY               (configMAX_PRIORITIES - 1)
#define configTIMER_QUEUE_LENGTH                10
#define configTIMER_TASK_STACK_DEPTH            configMINIMAL_STACK_SIZE

/* ---- Hooks and diagnostics --------------------------------------------- */
#define configUSE_IDLE_HOOK                     0
#define configUSE_TICK_HOOK                     0
#define configUSE_MALLOC_FAILED_HOOK            1
#define configCHECK_FOR_STACK_OVERFLOW          0 /* not meaningful on the POSIX port */
#define configUSE_TRACE_FACILITY                1
#define configGENERATE_RUN_TIME_STATS           0
#define configUSE_STATS_FORMATTING_FUNCTIONS    0

/* ---- Optional API functions -------------------------------------------- */
#define INCLUDE_vTaskPrioritySet                1
#define INCLUDE_uxTaskPriorityGet               1
#define INCLUDE_vTaskDelete                     1
#define INCLUDE_vTaskSuspend                    1
#define INCLUDE_xTaskDelayUntil                 1
#define INCLUDE_vTaskDelay                      1
#define INCLUDE_xTaskGetSchedulerState          1
#define INCLUDE_xTaskGetCurrentTaskHandle       1
#define INCLUDE_uxTaskGetStackHighWaterMark     1
#define INCLUDE_eTaskGetState                   1
#define INCLUDE_xTaskGetIdleTaskHandle          1
#define INCLUDE_xTimerPendFunctionCall          1
#define INCLUDE_xSemaphoreGetMutexHolder        1

/* ---- Assertions -------------------------------------------------------- */
/* On an MCU this would typically disable interrupts and spin so a debugger
 * can inspect the state. On the host we print and abort, so the program stops with a clear
 * message. */
void host_assert_failed(const char *file, int line);
#define configASSERT(x)                                  \
    do {                                                 \
        if ((x) == 0) {                                  \
            host_assert_failed(__FILE__, __LINE__); \
        }                                                \
    } while (0)

/* ---- Host helper (freertos_hooks.c) ---------------------------------- */
/* Called from a task: ends the scheduler so vTaskStartScheduler() returns in
 * main(), which can then print results. Never returns. POSIX port only. */
void host_end_scheduler(void);

#endif /* FREERTOS_CONFIG_H */
