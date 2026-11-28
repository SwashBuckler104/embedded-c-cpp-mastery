# 05 · Core · Share a counter with an ISR: the critical section

**Type:** implement · **Time:** 20 min

An ISR adds to a pending-events counter. The main loop takes the whole count and resets it.
On a Cortex-M, `pending += n` in the ISR is safe, because the main loop can't interrupt the
ISR. But the main loop's read-and-clear *can* be interrupted between the read and the write,
and then the ISR's events are wiped out.

Protect the main loop's side with a critical section built from the injected primitives (on a
real Cortex-M: save PRIMASK, `cpsid i`, then restore the saved value):

```c
typedef struct {
    uint32_t (*irq_save)(void);          /* mask interrupts, return the previous state */
    void (*irq_restore)(uint32_t state); /* restore exactly that state */
} irq_ops_t;

void     events_init(const irq_ops_t *ops);
void     events_post_from_isr(uint32_t n);   /* ISR context: already atomic w.r.t. main */
uint32_t events_take(void);                  /* main loop: return the pending count and reset it */
```

The test runs a real "ISR" thread. While it executes `events_post_from_isr`, it holds the same
lock the fake `irq_save` takes, so it behaves exactly like an interrupt that can't fire while
interrupts are masked. Run it with `--preset tsan`.

<details><summary>Hint 1</summary>

`const uint32_t s = ops->irq_save(); n = pending; pending = 0; ops->irq_restore(s); return n;`
</details>
<details><summary>Hint 2</summary>

Restore the *saved* state rather than unconditionally enabling interrupts, so `events_take`
also works when called from code that already masked them.
</details>
<details><summary>Hint 3</summary>

Keep the masked region down to these two statements. Interrupt latency is the price of every
masked cycle.
</details>

## Follow-ups
- PRIMASK vs BASEPRI: what does masking with BASEPRI allow that PRIMASK doesn't?
  (Higher-priority interrupts that don't touch this data still run.)
- Could you avoid masking entirely? (Use an atomic exchange, or have the ISR only increment a
  free-running counter and let main compute the difference from its last snapshot.)
