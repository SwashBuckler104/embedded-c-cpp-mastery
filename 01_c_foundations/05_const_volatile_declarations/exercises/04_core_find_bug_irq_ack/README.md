# 04 · Core · Find the bug: the interrupt acknowledge that loses events

**Type:** find the bug · **Time:** 15 min

A peripheral has a read-only pending-flags register `ISR` and a write-1-to-clear register
`ICR`. Writing a 1 to bit *n* of `ICR` clears pending bit *n* in `ISR`. Writing 0 leaves it
alone. Many STM32 peripherals work like this.

The RX handler below works on the bench. In the field, transmit-complete and error events are
occasionally never handled. Fix [`exercise.c`](exercise.c) without changing the signature.

```c
typedef struct {
    volatile const uint32_t ISR;  /* pending flags, read-only   */
    volatile uint32_t ICR;        /* write 1 to clear a flag    */
} irq_regs_t;

#define IRQ_RX  (1u << 0)
#define IRQ_TX  (1u << 1)
#define IRQ_ERR (1u << 3)

/* If RX is pending: acknowledge RX (and only RX), return true. Else return false. */
bool handle_rx_irq(irq_regs_t *r);
```

<details><summary>Hint 1</summary>

What value is written to `ICR` when RX and TX are both pending at the same moment?
</details>
<details><summary>Hint 2</summary>

With write-1-to-clear registers you write exactly the bits you have handled, never a value you
read back.
</details>
<details><summary>Hint 3</summary>

`r->ICR = IRQ_RX;` and nothing else. Also note that `ISR` is `const volatile`: the compiler
stops you writing it, but it can't stop you clearing it indirectly through `ICR`.
</details>
