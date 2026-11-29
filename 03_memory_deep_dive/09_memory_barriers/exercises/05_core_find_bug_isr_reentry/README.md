# 05 · Core · Find the bug: the 1 kHz tick that counts 2 kHz

**Type:** find the bug · **Time:** 15 min

A timer interrupt fires every millisecond and increments a tick counter. On a Cortex-M4 at
168 MHz the counter runs at twice the expected rate, but only in the optimised build. Stepping
through in the debugger, everything looks right.

```c
void TIM2_IRQHandler(void);  /* increments the tick count, clears TIM2_SR's UIF flag */
uint32_t ticks(void);
```

The test models what happens on the bus: a write to a peripheral sits in the core's **write
buffer** and reaches the peripheral later, when a barrier forces it out, when the core reads a
peripheral register, or when the next peripheral write pushes it. The exception return doesn't
wait for it. If the peripheral's interrupt line is still asserted when the handler returns, the
NVIC takes the interrupt again.

Find the bug in [`exercise.c`](exercise.c) and fix it.

```sh
ctest --preset debug -L exercise -R find_bug_isr_reentry --output-on-failure
```

<details><summary>Hint 1</summary>

The flag clear is the handler's last instruction. Has it reached the timer by the time the
handler returns?
</details>
<details><summary>Hint 2</summary>

Make the clear complete before returning: a `DSB` after it, or a read back of the same
peripheral's register. The debugger hides the bug because stepping gives the write buffer
all the time it needs to drain.
</details>
