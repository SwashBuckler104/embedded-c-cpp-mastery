# 07 · Interview · An ISR-to-task pipeline that never blocks the ISR

**Type:** implement (FreeRTOS) · **Time:** 30-40 min · needs `--preset freertos`

A CAN receive ISR must hand each frame to a processing task. The ISR may run in bursts faster
than the task, and it must **never block**. When the queue is full it drops the frame and counts
the overrun, so the system can report "lost N frames" instead of silently corrupting timing.

```c
typedef struct { uint32_t id; uint8_t len; uint8_t data[8]; } can_frame_t;
#define RX_DEPTH 8

void can_rx_init(void);                     /* create the queue statically */
/* "ISR": enqueue without blocking; on a full queue, count an overrun. Yields if it woke
 * a higher-priority task. */
void can_rx_isr(const can_frame_t *f);
/* Task side: wait up to `timeout` for the next frame. */
bool can_rx_get(can_frame_t *out, TickType_t timeout);
uint32_t can_rx_overruns(void);
```

## Constraints
- `xQueueSendToBackFromISR(q, f, &woken)` returns `errQUEUE_FULL` instead of blocking. Count it.
  Then `portYIELD_FROM_ISR(woken)`.
- The overrun counter is written in the ISR and read in task context. On a 32-bit MCU a single
  aligned 32-bit read is atomic, but make the intent explicit (a C11 atomic, or a critical
  section for the read).
- Frames that do get through arrive complete and in order (the test checks sequence numbers).

<details><summary>Hint 1</summary>

The ISR never takes a timeout argument: FromISR APIs simply fail when they can't proceed.
</details>
<details><summary>Hint 2</summary>

`if (xQueueSendToBackFromISR(s_q, f, &woken) != pdPASS) s_overruns++;`
</details>
<details><summary>Hint 3</summary>

Should the ISR drop the newest frame or overwrite the oldest? For control messages the newest
is usually more valuable. A depth-1 queue with `xQueueOverwriteFromISR` gives "latest only"
semantics.
</details>

## Follow-ups
- How deep should the queue be? (Worst-case burst length × processing time ÷ inter-frame time,
  plus margin. Then monitor the high-water mark with `uxQueueMessagesWaiting`.)
- Where would you do the CAN ID filtering: hardware filters, the ISR, or the task?
