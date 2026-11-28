# 02 · Core · Poll a status register with a timeout

**Type:** implement · **Time:** 15 min

Drivers constantly wait for a hardware flag ("transmit buffer empty", "conversion done").
Waiting forever is a classic field failure: one broken sensor hangs the whole system. Implement
a bounded poll.

```c
/* Read *status up to max_polls times. Return true as soon as every bit in
 * `mask` is set. Between two reads, call wait_tick() once (it models time
 * passing: a short delay or a timer check). Return false if the bits never
 * all appeared. max_polls == 0 means "don't read at all" and returns false. */
bool wait_bits_set(const volatile uint32_t *status, uint32_t mask, uint32_t max_polls,
                   void (*wait_tick)(void));
```

## Constraints
- Re-read the register on every iteration (that's what `volatile` guarantees).
- Call `wait_tick` exactly `reads - 1` times, never after the last read.
- `mask == 0` is trivially satisfied on the first read.

**Expected complexity:** O(max_polls).

<details><summary>Hint 1</summary>

`(value & mask) == mask` tests "all bits set". `(value & mask) != 0` would test "any bit set",
which is a common bug.
</details>
<details><summary>Hint 2</summary>

Loop `for (i = 0; i < max_polls; i++)`: read, test, and if `i + 1 < max_polls` call
`wait_tick()`.
</details>
<details><summary>Hint 3</summary>

Read into a local once per iteration. Don't read the register twice for one decision, because
the value may change between the reads.
</details>
