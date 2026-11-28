# 05 · Core · Find the bug: the loop that never sees the interrupt

**Type:** find the bug · **Time:** 15-20 min

`wait_for_timer` arms a 5 ms timer whose interrupt handler (a `SIGALRM` handler stands in for an
ISR) sets a flag, and spins until it sees the flag. It's compiled at `-O2`, like release firmware
(see the `EMB-COMPILE-OPTIONS` line). The test gives it a budget of billions of spins, and it either
returns immediately or runs out the whole budget with the flag never seen.

Don't guess. Read the generated code:

```sh
gcc -O2 -S -fno-asynchronous-unwind-tables -fcf-protection=none \
    00_toolchain_and_debugging/05_reading_assembly/exercises/05_core_find_bug_hoisted_poll/exercise.c -o - \
    | sed -n '/^wait_for_timer:/,/ret/p'
```

Find where (and how many times) the flag is loaded relative to the loop, explain why the compiler
is allowed to do that, and fix [`exercise.c`](exercise.c).

<details><summary>Hint 1</summary>

Look for the instruction that reads `g_timer_done`. Is it inside the loop body, or before it?
</details>
<details><summary>Hint 2</summary>

Nothing in the loop writes the flag, and a signal handler isn't something the compiler sees as a
writer, so it may load the value once (or delete the loop and compute the final count directly).
That's legal: the program has no way to tell, *unless* the object is `volatile`.
</details>
<details><summary>Hint 3</summary>

The C standard's answer for a flag written by a signal handler is `volatile sig_atomic_t`. On an MCU,
an ISR flag is `volatile` (and needs atomicity and ordering care: see module 04). Between threads,
use C11 atomics, not `volatile`.
</details>
