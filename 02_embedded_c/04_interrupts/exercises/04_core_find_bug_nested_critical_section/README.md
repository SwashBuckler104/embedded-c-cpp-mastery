# 04 · Core · Find the bug: the critical section that ends too early

**Type:** find the bug · **Time:** 15 min

A flash driver protects its write sequence with a critical section, and so does the logger it
calls. On the target these map to `cpsid i` / `cpsie i`. Here `irq_disable()`, `irq_enable()` and
`primask_get()`/`primask_set()` are provided by the test, which simulates PRIMASK and records
whether interrupts were masked during each step of the flash sequence.

```c
void flash_program_word(uint32_t addr, uint32_t value);   /* must run with interrupts masked */
void log_event(uint16_t code);                            /* called from both masked and unmasked code */
```

The flash controller occasionally reports a sequence error when an interrupt fires mid-write.
The sequence looks fully protected. Find the bug in [`exercise.c`](exercise.c) and fix it, so
that the critical sections nest correctly.

<details><summary>Hint 1</summary>

What is the interrupt state just after `log_event` returns, when it was called with interrupts
already masked?
</details>
<details><summary>Hint 2</summary>

`log_event` ends with `irq_enable()`, which unmasks interrupts unconditionally, including in the
middle of the caller's critical section.
</details>
<details><summary>Hint 3</summary>

Save and restore: `uint32_t saved = primask_get(); irq_disable(); ...; primask_set(saved);`. Never
call a bare "enable" at the end of a critical section that might be nested.
</details>
