# 02 · Warm-up · Quiz: what does volatile guarantee?

**Type:** quiz · **Time:** 10 min

Answer `true` or `false` for each statement. Write `<n> <answer>` per line in
[`answer.txt`](answer.txt).

| # | Statement |
|---|---|
| 1 | Declaring a counter `volatile` makes `counter++` atomic. |
| 2 | `volatile` stops the compiler from keeping the variable's value in a register across accesses. |
| 3 | A `volatile` access emits a hardware memory barrier instruction. |
| 4 | The compiler keeps volatile accesses in program order relative to other volatile accesses. |
| 5 | The compiler keeps volatile accesses in program order relative to *non-volatile* accesses. |
| 6 | Reading an aligned `volatile uint32_t` written by an ISR is a single, untearable access on a Cortex-M3. |
| 7 | Reading a `volatile uint64_t` written by an ISR on a Cortex-M4 can return a torn (half-old, half-new) value. |
| 8 | In C11, a `volatile` variable written by one thread and read by another with no other synchronisation is a data race. |
| 9 | `volatile sig_atomic_t` is the standard type for a flag set by a signal handler. |
| 10 | A relaxed atomic increment can't tear or lose updates, but orders no other memory accesses. |

<details><summary>Hint 1</summary>

`volatile` is about the *compiler's* treatment of accesses to one object. It says nothing about
the CPU or other threads.
</details>
<details><summary>Hint 2</summary>

A 32-bit core moves 64-bit values in two 32-bit accesses, and an interrupt can land between them.
</details>
<details><summary>Hint 3</summary>

The C11 memory model doesn't treat `volatile` as synchronisation.
</details>
