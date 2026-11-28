# 01 · Warm-up · Quiz: what may an interrupt handler do?

**Type:** quiz · **Time:** 5-10 min

For each action inside an interrupt service routine on a Cortex-M running bare metal or
FreeRTOS, answer `ok`, `avoid` (legal, but harms latency or robustness, so do it in a task
instead), or `never` (wrong: can deadlock, corrupt or crash).

| # | Action in an ISR |
|---|---|
| 1 | read the peripheral's data register and push the byte into a lock-free ring buffer |
| 2 | call `malloc` to allocate a buffer for the message |
| 3 | call `printf` to log the event over a UART |
| 4 | take a mutex that the main loop also uses |
| 5 | clear the peripheral's interrupt flag |
| 6 | busy-wait 2 ms for a sensor to finish a conversion |
| 7 | call `xQueueSendFromISR` and then `portYIELD_FROM_ISR` |
| 8 | call `vTaskDelay(10)` |
| 9 | set a `volatile` flag that the main loop polls |
| 10 | compute an FFT over 1024 samples |
| 11 | increment a counter shared with the main loop, when the main loop's own read-modify-write of it runs inside a critical section |
| 12 | call `xQueueSend` (the non-`FromISR` version) with a timeout of 0 |

Write one line per action in [`answer.txt`](answer.txt), formatted like `1 ok`.

<details><summary>Hint 1</summary>

An ISR can't block: no mutexes, delays or blocking queue operations. Anything that might wait
for the code it interrupted can deadlock.
</details>
<details><summary>Hint 2</summary>

`malloc` and `printf` aren't reentrant in most C libraries, and they're slow and unbounded in time.
</details>
<details><summary>Hint 3</summary>

FreeRTOS: only APIs ending in `FromISR` may be called from an interrupt, even with a zero timeout.
</details>
