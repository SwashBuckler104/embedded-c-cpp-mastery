# 06 · Core · Find the bug: the receive path that drops bytes under load

**Type:** find the bug · **Time:** 25 min

The UART receive interrupt follows the textbook advice: do as little as possible, defer the rest
to a task. On the bench, typing into a terminal, every character arrives. Streaming a firmware
image at 1 Mbaud, about one byte in five goes missing, more when the system is busy, and the
overrun counter stays at zero.

```c
void uart_rx_isr(uint8_t byte) { s_latest = byte; s_pending = true; }

void uart_task_poll(void) {
    if (s_pending) { handle_byte(s_latest); s_pending = false; }
}
```

There are **two** ways this hand-off loses data, plus a missing feature (the overrun count).
Rewrite [`exercise.c`](exercise.c) so the requirements in [`api.h`](api.h) hold. The test runs the
ISR and the task as plain function calls, including an "interrupt" in the middle of
`handle_byte`.

```sh
ctest --preset debug -L exercise -R deferred_handoff --output-on-failure
```

<details><summary>Hint 1</summary>

How many bytes can a `bool` and a `uint8_t` describe? What happens when five interrupts fire
before the task runs once?
</details>
<details><summary>Hint 2</summary>

Suppose a byte arrives while `handle_byte` is running. What does `s_pending = false` do to it?
</details>
<details><summary>Hint 3</summary>

A single-producer, single-consumer ring: the ISR writes the byte and then advances `head`; the
task reads at `tail` and advances it. Each index has one writer. See
[04 Lock-free queues](../../../04_lock_free_queues/lesson.md).
</details>
