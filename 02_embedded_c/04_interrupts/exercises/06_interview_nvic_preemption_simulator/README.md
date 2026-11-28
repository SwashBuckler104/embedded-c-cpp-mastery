# 06 · Interview · Simulate NVIC preemption

**Type:** implement · **Time:** 35-45 min

"Two interrupts become pending while a third is running. Which one runs next, and does it preempt?"
Answering that precisely is what interrupt-priority design is about. Write the decision logic of
an NVIC:

```c
#define NIRQ 32
typedef struct {
    uint8_t  prio[NIRQ];   /* priority value 0..2^bits-1, lower = more urgent */
    uint32_t enabled, pending, active;   /* one bit per IRQ */
    uint32_t prigroup;     /* splits prio into group (preemption) and sub priority, as in exercise 02 */
    uint32_t bits;         /* implemented priority bits */
} nvic_t;

void nvic_set_pending(nvic_t *n, unsigned irq);
int  nvic_next(const nvic_t *n);     /* IRQ that would be taken now, or -1 */
void nvic_enter(nvic_t *n, unsigned irq);   /* pending -> active */
void nvic_exit(nvic_t *n, unsigned irq);    /* active -> inactive */
```

## The rules
- The **execution priority** is the lowest *group* priority among active IRQs, or "thread mode"
  (lower urgency than every IRQ) if none is active.
- A pending, enabled IRQ is taken only if its group priority is **strictly** lower (more urgent)
  than the execution priority. Equal group priority never preempts, whatever the subpriority.
- Among the IRQs that qualify: the lowest group priority wins, then the lowest subpriority, then
  the lowest IRQ number.
- An IRQ that's already active can't be taken again until it exits (its pending bit can be set
  again meanwhile, and it runs after it exits).

**Expected complexity:** O(NIRQ) per decision.

## Follow-ups
- What are tail-chaining and late arrival, and how do they change the timing (not the order)?
- Why does FreeRTOS on Cortex-M require all priority bits to be preemption bits (PRIGROUP 3 on
  a 4-bit device)?

<details><summary>Hint 1</summary>

Split a priority with the formula from exercise 02:
`group = prio >> sub_bits`, `sub = prio & ((1 << sub_bits) - 1)`.
</details>
<details><summary>Hint 2</summary>

Execution priority: loop over active IRQs, keeping the minimum group. Use a value such as 256 for
thread mode, larger than any group.
</details>
<details><summary>Hint 3</summary>

Candidates are `pending & enabled & ~active`. Track the best by comparing `(group, sub, irq)` in that
order.
</details>
