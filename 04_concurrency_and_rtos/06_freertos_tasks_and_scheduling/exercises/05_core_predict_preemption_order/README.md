# 05 · Core · Predict the output: who runs when?

**Type:** predict the output (FreeRTOS) · **Time:** 15 min · needs `--preset freertos`

Three tasks log a letter each time they reach a point in their code. Predict the complete log,
in order. Write it as a single line of letters in [`answer.txt`](answer.txt). The test runs this
exact program and compares.

```c
/* priorities: H = 3, M = 2, L = 1. The scheduler starts with all three Ready. */
static void task_L(void *p) {           static void task_M(void *p) {
    log('L');                               log('M');
    vTaskPrioritySet(h_task_H, 3);          vTaskDelay(10);           /* blocks 10 ticks */
    log('l');                               log('m');
    vTaskResume(h_task_H);                  vTaskSuspend(NULL);
    log('x');                           }
    vTaskSuspend(NULL);
}                                       static void task_H(void *p) {
                                            log('H');
                                            vTaskSuspend(NULL);       /* waits for L */
                                            log('h');
                                            vTaskSuspend(NULL);
                                        }
```

(After the log is complete, a supervisor stops the scheduler. `vTaskPrioritySet` to the
priority a task already has changes nothing.)

<details><summary>Hint 1</summary>

At start, the highest-priority Ready task runs first, and runs until it blocks or suspends.
</details>
<details><summary>Hint 2</summary>

When a running task makes a *higher*-priority task Ready (by resuming it), the higher task runs
immediately: preemption happens inside the `vTaskResume` call.
</details>
<details><summary>Hint 3</summary>

M wakes up from its delay ten ticks later. Where is L at that point? Is L at a point where it
can be preempted?
</details>
