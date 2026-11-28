# 04 · Core · Read a 64-bit timer through two 32-bit registers

**Type:** implement · **Time:** 15-20 min

Many MCUs expose a free-running 64-bit counter (a microsecond timestamp, or the DWT cycle
counter extended in software) as two 32-bit registers, `HI` and `LO`. The counter keeps
running while you read it. If `LO` wraps from `0xFFFFFFFF` to `0` between your two reads, a
naive `HI << 32 | LO` is off by about 2^32. That's a 71-minute jump in a microsecond timestamp,
which corrupts every timeout computed from it.

```c
typedef uint32_t (*reg_read_fn)(void);
/* Return a value the 64-bit counter actually held at some instant during the call. */
uint64_t timer_read64(reg_read_fn read_hi, reg_read_fn read_lo);
```

The test's fake hardware advances the counter by one between *every* register read, and starts
just below a wrap, so every naive read order fails.

## Constraints
- No critical section (it's often not allowed, or too expensive, in a hot timing path).
- Bounded retries in practice: the loop repeats only when `HI` changed, which happens once per
  2^32 ticks.

<details><summary>Hint 1</summary>

Read `HI`, then `LO`, then `HI` again. If both `HI` reads agree, no carry happened between them,
so `LO` belongs to that `HI`.
</details>
<details><summary>Hint 2</summary>

If they differ, loop and try again.
</details>
<details><summary>Hint 3</summary>

Alternative without a loop: if the second `HI` differs, re-read `LO` and use the second `HI`.
That's valid because after the carry, `LO` is small and won't wrap again soon.
</details>

## Follow-ups
- What changes if an ISR, rather than hardware, increments a software `uint64_t` counter?
  (Same tearing hazard on a 32-bit core. Use this retry, a critical section, or a sequence lock.)
- Why is reading a single 32-bit `volatile` register safe without any of this?
