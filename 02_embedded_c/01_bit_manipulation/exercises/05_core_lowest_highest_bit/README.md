# 05 · Core · Lowest bit, highest bit, next power of two

**Type:** implement · **Time:** 20 min

An RTOS scheduler finds the highest-priority ready task by locating the highest set bit in a
ready bitmap. A buddy allocator rounds sizes up to the next power of two. Implement these
without builtins.

```c
uint32_t lowest_set_bit(uint32_t x);  /* isolate it: 0x58 -> 0x08; 0 -> 0 */
int      ctz32(uint32_t x);           /* index of lowest set bit; -1 for 0 */
int      fls32(uint32_t x);           /* index of highest set bit; -1 for 0 */
uint32_t next_pow2(uint32_t x);       /* smallest power of two >= x; 0 -> 1; returns 0 if > 2^31 */
```

## Constraints
- No `__builtin_*` (the test compares against them).
- `fls32` in O(log 32) steps (binary search on the bit position), not a 32-step loop.

<details><summary>Hint 1</summary>

`x & (0u - x)` isolates the lowest set bit (two's complement negation, done in unsigned
arithmetic).
</details>
<details><summary>Hint 2</summary>

`fls32`: if `x >= 1u << 16`, the answer is at least 16, so shift right by 16 and add 16. Repeat
with 8, 4, 2, 1.
</details>
<details><summary>Hint 3</summary>

`next_pow2`: decrement, then smear the highest bit downwards
(`x |= x >> 1; x |= x >> 2; ... x |= x >> 16;`), then increment. Handle 0 and values above
`0x80000000` first.
</details>

## Follow-ups
- How does FreeRTOS use `configUSE_PORT_OPTIMISED_TASK_SELECTION` with `CLZ` on Cortex-M3+?
- What does `__builtin_clz(0)` return? (Undefined. Always guard it.)
