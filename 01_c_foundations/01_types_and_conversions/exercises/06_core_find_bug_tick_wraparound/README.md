# 06 · Core · Find the bug: the timeout that fails after 49.7 days

**Type:** find the bug · **Time:** 15 min

A 1 kHz system tick counter is a free-running `uint32_t` that wraps from `0xFFFFFFFF` to 0
every 2^32 ms, about 49.7 days. Drivers use `timed_out()` to implement timeouts:

```c
/* start: tick when the operation began; timeout_ms: allowed duration (< 2^31 ms).
 * True once at least timeout_ms ticks have elapsed since start. */
bool timed_out(uint32_t now, uint32_t start, uint32_t timeout_ms);
```

The function in [`exercise.c`](exercise.c) passed every bench test. A unit in the field locks
up when a timeout spans the wrap: one operation never times out, and another times out
immediately. Fix it.

```
 tick:  ... 0xFFFFFFF0  0xFFFFFFFF  0x00000000  0x0000000F ...
                 start                              now      (elapsed: 31 ms)
```

<details><summary>Hint 1</summary>

What is `start + timeout_ms` when `start` is close to `0xFFFFFFFF`?
</details>
<details><summary>Hint 2</summary>

Unsigned subtraction is arithmetic modulo 2^32, so `now - start` is the correct elapsed time
even across the wrap (as long as the real elapsed time is below 2^32).
</details>
<details><summary>Hint 3</summary>

Compare *durations*, never absolute times: `now - start >= timeout_ms`. The same rule applies
to any wrapping counter: sequence numbers, timer captures, ring-buffer indices.
</details>
