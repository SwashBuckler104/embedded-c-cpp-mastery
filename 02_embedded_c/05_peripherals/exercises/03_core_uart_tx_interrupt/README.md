# 03 · Core · Interrupt-driven UART transmit with a ring buffer

**Type:** implement · **Time:** 30-40 min

Polling a UART at 115200 baud wastes about 87 µs of CPU per byte. The standard design queues
outgoing bytes in a ring buffer and lets the "transmit data register empty" (`TXE`) interrupt
feed the hardware one byte at a time:

```
 uart_write("hello")  ──► ring buffer ──► uart_tx_isr(): on TXE, DR = next byte
        └─ enable TXEIE                         └─ queue empty: disable TXEIE (or TXE fires forever)
```

```c
#define UART_TXBUF 16   /* power of two */
typedef struct {
    volatile uint32_t SR;    /* bit 7 TXE: DR can take a byte */
    volatile uint32_t DR;
    volatile uint32_t CR1;   /* bit 7 TXEIE: interrupt on TXE */
} uart_regs_t;

void   uart_tx_init(uart_tx_t *u, uart_regs_t *regs);
size_t uart_write(uart_tx_t *u, const uint8_t *data, size_t n);  /* queue what fits; returns bytes queued */
void   uart_tx_isr(uart_tx_t *u);                                 /* called by the "hardware" on TXE */
```

## Rules
- `uart_write` never blocks and never touches `DR`. It queues bytes, then sets `TXEIE`.
- `uart_tx_isr` writes `DR` only when `TXE` is set. If the queue is empty, it clears `TXEIE` and
  returns.
- The ring uses free-running indices (`head` written only by `uart_write`, `tail` only by the ISR),
  so all `UART_TXBUF` slots are usable and no critical section is needed for the data. The `CR1`
  read-modify-write in `uart_write` races with the ISR's: protect it with `irq_save()`/
  `irq_restore()` (provided by the test).
- Access registers only through `mmio_read`/`mmio_write`.

<details><summary>Hint 1</summary>

Count = `head - tail` (unsigned wrap). Free space = `UART_TXBUF - count`.
</details>
<details><summary>Hint 2</summary>

ISR: `if (!(SR & TXE)) return; if (head == tail) { CR1 &= ~TXEIE; return; } DR = buf[tail % N]; tail++;`
</details>
<details><summary>Hint 3</summary>

Publish the bytes (advance `head`) *before* enabling the interrupt, so the ISR never sees
`TXEIE` set with an index that doesn't cover the new data yet.
</details>
