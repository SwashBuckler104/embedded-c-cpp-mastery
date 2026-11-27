# Interrupts and Atomics

## The execution model

A bare-metal MCU runs `main()` in an infinite loop. Hardware events (byte received, timer
expired, DMA done) **interrupt** it: the CPU saves registers, jumps to the ISR, then returns
to exactly where it was. From `main()`'s point of view, an ISR can run *between any two
instructions*. That's the same hazard as preemptive threads.

## Rules for ISRs

1. Keep them **short**: grab the data, push it to a queue, set a flag, return.
2. **Never block**: no mutexes, no `delay()`, no waiting for another interrupt.
3. Avoid `printf`, `malloc` and anything else that isn't re-entrant.
4. Share data with `main` only through atomics, lock-free queues, or short critical sections.
5. Mark shared variables `std::atomic` (or at least `volatile` for single-word flags on
   single-core parts — but prefer atomics).

## volatile vs atomic

| | `volatile` | `std::atomic` |
|---|---|---|
| Forces a real memory access | ✅ | ✅ |
| Read-modify-write (`++`) is indivisible | ❌ | ✅ |
| Orders surrounding memory accesses | ❌ | ✅ (acquire/release/seq_cst) |
| Use for | hardware registers | data shared with ISRs / other cores |

`_1` shows `volatile` losing ~40 % of increments under contention.

## Is my atomic lock-free?

- **Cortex-M3/M4/M7/M33** have `LDREX/STREX`, so 8/16/32-bit atomics are lock-free.
- **Cortex-M0/M0+** (ARMv6-M) has no exclusive access instructions. Plain atomic *loads and
  stores* of aligned words are fine, but `fetch_add`/`compare_exchange` need a library
  fallback or a critical section.
- Check with `static_assert(std::atomic<T>::is_always_lock_free)`.

## Memory ordering in one picture

```
Producer (ISR / core 0)                 Consumer (main / core 1)
  buf = data;                              if (ready.load(acquire)) {
  ready.store(true, release);  ───────▶        use(buf);   // guaranteed to see data
                                           }
```

- `relaxed` — atomicity only; fine for statistics counters.
- `release` on the store **publishes** every write before it.
- `acquire` on the load **sees** everything published before the matching release.
- `seq_cst` (default) — the strongest and simplest; a little slower on multi-core.

## Critical sections on bare metal

```cpp
class InterruptLock {            // see 02_oop/_4
    uint32_t primask_;
public:
    InterruptLock()  : primask_(__get_PRIMASK()) { __disable_irq(); }
    ~InterruptLock() { __set_PRIMASK(primask_); }   // restore, don't blindly enable
};
```

Keep them to a few microseconds: while interrupts are off, you can miss UART bytes and timer ticks.

## The SPSC queue

One producer and one consumer, each writing only its **own** index: no locks needed. This
is the standard way to move bytes from a UART ISR to the main loop. It's wait-free,
constant-time and needs no interrupt disabling.
