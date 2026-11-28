# 03 · Core · Measure stack usage by painting

**Type:** implement · **Time:** 20 min

How big must a task's stack be? Static analysis (`-fstack-usage`, call-graph tools) gives an
upper bound when there's no recursion or function pointers. The empirical method is **stack
painting**: fill the stack with a known pattern at start-up, run the worst-case scenario, then
find the deepest word that no longer holds the pattern. FreeRTOS's
`uxTaskGetStackHighWaterMark` works exactly like this.

The stack grows **down**: it starts at `hi` and is consumed toward `lo`.

```
 lo (stack limit)                                        hi (initial SP)
 [A5A5A5A5][A5A5A5A5][A5A5A5A5][ used ][ used ][ used ][ used ]
  <------ never touched -------><------- high-water mark ----->
```

```c
#define STACK_PAINT 0xA5A5A5A5u
void   stack_paint(uint32_t *lo, uint32_t *hi);                 /* fill [lo, hi) */
/* Bytes used at the deepest point: from hi down to the lowest overwritten word. */
size_t stack_high_water_bytes(const uint32_t *lo, const uint32_t *hi);
/* Bytes never touched (the safety margin): from lo up to the first overwritten word. */
size_t stack_free_bytes(const uint32_t *lo, const uint32_t *hi);
```

## Constraints
- `stack_free_bytes + stack_high_water_bytes == (hi - lo) * 4` always.
- Scan from the **lo** end: that's O(free words), and it's what makes the check cheap enough
  to run in an idle hook.

<details><summary>Hint 1</summary>

Walk `p` from `lo` upward while `p < hi && *p == STACK_PAINT`. The count of words passed is
the free space.
</details>
<details><summary>Hint 2</summary>

A local variable that happens to contain `0xA5A5A5A5` makes the measurement slightly
optimistic. Why is that acceptable?
</details>
<details><summary>Hint 3</summary>

On the target you'd paint from the reset handler, before any function call uses the stack, and
leave the top few words alone because the handler's own frame is in use.
</details>

## Follow-ups
- Name three other stack-overflow detection mechanisms (a canary word at the limit checked in
  the context switch, an MPU guard region, the ARMv8-M `MSPLIM`/`PSPLIM` registers). What does
  each catch, and when?
- Why can't painting detect an overflow that *already* corrupted a neighbour?
