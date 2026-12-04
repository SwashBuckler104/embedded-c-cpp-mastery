# 45-minute mock interview: embedded C/C++ technical round

A realistic script for a generic embedded or systems technical interview. Run it with a partner
playing the interviewer, or alone with a timer: read each prompt, answer out loud or on paper,
*then* open the model answer. Write code in a plain editor with autocomplete off. Each section
links to the exercise that checks your code.

| Time | Section |
|---|---|
| 0:00-0:03 | Warm-up |
| 0:03-0:12 | C rapid fire |
| 0:12-0:24 | Coding 1: memory |
| 0:24-0:31 | Memory and system knowledge |
| 0:31-0:41 | Coding 2: concurrency |
| 0:41-0:45 | RTOS design discussion and your questions |

## 0:00 Warm-up (3 min)

> "Walk me through the most interesting low-level bug you've debugged. How did you find it?"

<details><summary>What a strong answer contains</summary>

The symptom, then the hypothesis, the tool or measurement that narrowed it down (sanitizer,
debugger watchpoint, logic analyser, map file, fault registers), the root cause, the fix, and
what you changed so that class of bug can't recur (a test, a static assert, a warning flag, a
review rule). Keep it to two minutes and quantify it ("one reset per ~3 hours").
</details>

## 0:03 C rapid fire (9 min, about 1 minute each)

1. What does `sizeof` return for an array parameter? Why?
2. Explain `const int *p`, `int *const p` and `const volatile uint32_t *const r`.
3. Three meanings of `static`?
4. Is `volatile` enough to share a counter with an ISR?
5. Name five kinds of undefined behaviour and the tool that finds each.
6. What's `sizeof(struct { char a; int b; char c; })` on a typical 32/64-bit target, and how do
   you shrink it?
7. Test whether `x` is a power of two. Align `p` up to 64 bytes.
8. `memcpy` vs `memmove`?
9. What is strict aliasing? How do you read a float's bits correctly?

<details><summary>Model answers</summary>

1. The pointer size: `T a[N]` as a parameter is `T *a`. Pass the length separately.
   ([lesson](../../01_c_foundations/03_pointers_and_arrays/lesson.md))
2. A pointer to const int. A const pointer to int. A const pointer to a read-only, always-reread
   32-bit register.
3. File-scope internal linkage. Block-scope static storage duration. C++ class members (one per
   class).
4. No. `++` is load, add, store. Use an atomic, or mask interrupts around the main loop's
   read-modify-write.
5. Signed overflow (UBSan), out-of-bounds and use-after-free (ASan), data race (TSan), shift by
   ≥ width (UBSan), uninitialised read (MSan or Valgrind), aliasing (mostly review).
6. 12 (padding after `a` and at the tail). Reorder to `int b; char a; char c;` to get 8.
7. `x && !(x & (x - 1))`. `(p + 63) & ~(uintptr_t)63`.
8. `memmove` allows overlap by choosing the direction. `memcpy` requires disjoint ranges.
9. Objects may only be accessed via compatible types or `char`. Use
   `memcpy(&u, &f, 4)` / `std::bit_cast`.
</details>

## 0:12 Coding 1: memory (12 min)

> "Implement `void *my_memmove(void *dst, const void *src, size_t n)`. Then: how would you make
> it faster? What changes if `dst` and `src` have different alignment?"

Write it, then check it with
[`03_memory_deep_dive/04_memcpy_memmove/exercises/03_core_memmove`](../../03_memory_deep_dive/04_memcpy_memmove/exercises/03_core_memmove/exercise.c),
and the stretch with [`07_interview_word_memmove`](../../03_memory_deep_dive/04_memcpy_memmove/exercises/07_interview_word_memmove/exercise.c).

<details><summary>Model answer and follow-ups</summary>

```c
void *my_memmove(void *dst, const void *src, size_t n) {
    unsigned char *d = dst;
    const unsigned char *s = src;
    if (d == s || n == 0) return dst;
    if ((uintptr_t)d < (uintptr_t)s || (uintptr_t)d >= (uintptr_t)s + n) {
        while (n--) *d++ = *s++;           /* forward: no harmful overlap */
    } else {
        d += n; s += n;
        while (n--) *--d = *--s;           /* backward: dst overlaps src's tail */
    }
    return dst;
}
```

- Faster: a byte prologue to word-align, then aligned word copies through a `may_alias` type, then
  a byte tail, in both directions.
- Different alignment: fall back to bytes, or load aligned words and merge with shifts
  (endian-dependent), or use unaligned loads where the CPU supports them (x86, Cortex-M3/M4
  single `LDR`).
- Why the `uintptr_t` comparison: relational comparison of unrelated pointers is UB. The integer
  comparison is implementation-defined but correct on flat memory.
- Testing: random sizes, offsets and overlap shifts against libc, guard bytes, ASan.
</details>

## 0:24 Memory and system knowledge (7 min)

1. What happens between reset and `main()` on a Cortex-M?
2. Why do embedded systems avoid `malloc` after init? What do they use instead?
3. How would you implement a fixed-block pool? What is its complexity?
4. How do you detect a stack overflow on an MCU?

<details><summary>Model answers</summary>

1. The core loads MSP from vector word 0 and PC from word 1 (Thumb bit set). The reset handler
   copies `.data` from flash to RAM, zeroes `.bss`, configures clocks and the FPU, runs
   constructors (`__libc_init_array`), and calls `main`.
   ([lesson](../../03_memory_deep_dive/01_storage_layout/lesson.md))
2. Non-deterministic timing, fragmentation over uptime, untestable out-of-memory, and not usable
   from ISRs. MISRA bans it. Instead: static allocation, fixed pools, arenas, slabs.
3. A static array of equal blocks with a free list threaded through the free blocks (the next
   pointer stored inside). Alloc pops, free pushes: O(1), with no external fragmentation. Use a
   critical section if it's shared with ISRs. ([exercise](../../03_memory_deep_dive/07_pools_and_arenas/exercises/03_core_fixed_block_pool/exercise.c))
4. Paint the stack and check the high-water mark, use a canary at the limit checked at context
   switches, an MPU no-access region, or ARMv8-M `PSPLIM`/`MSPLIM`. Avoid recursion and large
   locals.
</details>

## 0:31 Coding 2: concurrency (10 min)

> "A UART receive interrupt produces bytes, and a task consumes them. Write the queue between
> them. No locks, and the ISR must never block."

Check it with
[`04_concurrency_and_rtos/04_lock_free_queues/exercises/03_core_spsc_queue_c11`](../../04_concurrency_and_rtos/04_lock_free_queues/exercises/03_core_spsc_queue_c11/exercise.c)
under ThreadSanitizer (`-fsanitize=thread`; the topic README has the command).

<details><summary>Model answer and follow-ups</summary>

```c
#define CAP 256u   /* power of two */
typedef struct {
    uint8_t buf[CAP];
    _Alignas(64) atomic_uint head;   /* producer (ISR) only */
    _Alignas(64) atomic_uint tail;   /* consumer (task) only */
} spsc_t;

bool push(spsc_t *q, uint8_t v) {                      /* ISR */
    unsigned h = atomic_load_explicit(&q->head, memory_order_relaxed);
    unsigned t = atomic_load_explicit(&q->tail, memory_order_acquire);
    if (h - t == CAP) return false;                    /* full: count overrun, drop */
    q->buf[h & (CAP - 1)] = v;
    atomic_store_explicit(&q->head, h + 1, memory_order_release);
    return true;
}

bool pop(spsc_t *q, uint8_t *out) {                    /* task */
    unsigned t = atomic_load_explicit(&q->tail, memory_order_relaxed);
    unsigned h = atomic_load_explicit(&q->head, memory_order_acquire);
    if (h == t) return false;
    *out = q->buf[t & (CAP - 1)];
    atomic_store_explicit(&q->tail, t + 1, memory_order_release);
    return true;
}
```

- Why no lock: each index has a single writer, so there's no shared read-modify-write.
- Why release/acquire: the slot contents must be visible before the index that publishes them.
  On a single-core M4 it's free (compiler ordering only). On multicore it emits `DMB`.
- Why free-running indices: all slots usable, and full and empty are distinct, including after
  the 2^32 wrap.
- What if two ISRs produce? Then it's no longer SPSC: use one ring per ISR, a critical section,
  or CAS on `head`.
- How does the task wait efficiently? An ISR notifies the task (`vTaskNotifyGiveFromISR`) after a
  push, and the task blocks on `ulTaskNotifyTake` with a timeout.
</details>

## 0:41 RTOS design discussion (4 min)

> "A 1 kHz motor-control task and a slow logging task share an SPI bus. Sometimes the control
> task misses its deadline. What could be going on, and how do you fix and verify it?"

<details><summary>Model answer</summary>

Likely **priority inversion**: the logger holds the bus lock, and a medium-priority task preempts
the logger while the control task waits. That's unbounded if the lock is a binary semaphore.
Fix it with a mutex (priority inheritance) or priority ceiling, keep the critical section short,
or give the bus to a single gatekeeper task fed by a queue. Verify by measuring the control task's
blocking time and response time (trace tools, a GPIO toggle on a scope, `xTaskDelayUntil` miss
counts), and do response-time analysis including a blocking term. Also check: ISR priorities
relative to `configMAX_SYSCALL_INTERRUPT_PRIORITY`, timeouts on every take, and stack margins.
Measured in [exercise 04](../../04_concurrency_and_rtos/07_freertos_sync_and_ipc/exercises/04_core_find_bug_priority_inversion/exercise.c):
51 ticks of waiting with a semaphore, 17 with a mutex.
</details>

> "Do you have any questions for us?" Prepare two specific questions about the team's toolchain,
> verification practice or hardware.

## Scoring yourself

For each section give 0 (stuck), 1 (got there with hints) or 2 (clean and fast, with
follow-ups answered). Below 2 on a section means: redo that topic's interview-level exercises from
a blank file tomorrow, then run this script again in a few days.
