# 02 · Warm-up · Quiz: which primitive?

**Type:** quiz · **Time:** 10 min

For each situation, pick the best primitive. Write `<n> <letter>` per line in
[`answer.txt`](answer.txt).

**A** mutex · **B** counting semaphore · **C** binary semaphore (signalling) · **D** latch ·
**E** barrier · **F** read-write lock · **G** spinlock · **H** disable interrupts briefly

| # | Situation |
|---|---|
| 1 | Four DMA channels are shared by any number of driver threads; a thread needs any one free channel. |
| 2 | A UART receive ISR must wake the protocol task when a complete frame has arrived. |
| 3 | Two tasks append to the same log buffer; each append takes a few microseconds. |
| 4 | Main starts eight worker threads and must not start the experiment until all of them have finished initialising. Initialisation happens once. |
| 5 | Four threads each process a quarter of every camera frame; none may start frame *n*+1 until all have finished frame *n*. |
| 6 | A calibration table is read by every control loop at 1 kHz and rewritten by a parameter service a few times per minute. |
| 7 | Two cores of a multicore DSP update a shared mailbox structure; each update is a handful of instructions. |
| 8 | On a single-core Cortex-M4, the main loop and a timer ISR share a 64-bit timestamp. |
| 9 | A task must be the only one using an I2C bus for a multi-byte transaction, and the RTOS should apply priority inheritance if a higher-priority task waits for it. |
| 10 | On a single-core MCU, a task protects a 10-instruction critical section from other tasks with a spinlock. What should it use instead? |

<details><summary>Hint 1</summary>

Semaphores count or signal; a mutex has an owner (which is what makes priority inheritance
possible).
</details>
<details><summary>Hint 2</summary>

A latch counts down once; a barrier resets itself for the next phase.
</details>
<details><summary>Hint 3</summary>

A spinlock only makes sense if the holder is running on another core while you spin.
</details>
