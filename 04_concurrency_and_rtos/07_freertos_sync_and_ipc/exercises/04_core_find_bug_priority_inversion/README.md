# 04 · Core · Find the bug: the high-priority task that waits for everyone

**Type:** find the bug (FreeRTOS) · **Time:** 15-20 min · needs `--preset freertos`

A motor-control task (priority 3) and a logging task (priority 1) share an SPI bus guarded by a
lock. A telemetry task (priority 2) doesn't touch the bus. Under load, the motor task
occasionally waits far longer than the logger's short bus transaction, long enough to miss its
control deadline. Fix the lock in [`exercise.c`](exercise.c).

```c
/* Create the bus lock (statically). Called once before the scheduler starts. */
SemaphoreHandle_t bus_lock_create(void);
```

The test reproduces the scenario. The logger holds the bus for 20 ticks, the motor task asks
for it at tick 2, the telemetry task hogs the CPU from tick 3 to 53, and the test measures how
long the motor task waited.

<details><summary>Hint 1</summary>

While the motor task waits for the logger, who can preempt the logger?
</details>
<details><summary>Hint 2</summary>

A binary semaphore has no owner, so the kernel can't know whom to boost.
</details>
<details><summary>Hint 3</summary>

`xSemaphoreCreateMutexStatic`. A mutex records its holder and applies **priority inheritance**:
the logger temporarily runs at the motor task's priority until it releases the lock.
</details>

## Follow-ups
- Inheritance bounds the inversion to one critical section per lock. What's the *priority
  ceiling* protocol, and what does it add? (No chained blocking, and deadlock prevention.)
- Why must a mutex never be given from an ISR? (It has an owner, and inheritance makes no sense
  for an ISR.)
- The Mars Pathfinder lander reset repeatedly in 1997 from exactly this bug. How was it fixed
  remotely? (A VxWorks flag enabled priority inheritance on that mutex.)
