# 07 · Interview · Write a polled SPI driver from its register description

**Type:** implement · **Time:** 30-40 min

"Here's the register description of an SPI peripheral. Write a full-duplex transfer function."
It's a classic interview task, because it shows whether you respect status flags, bound every wait,
and know that SPI receives a byte for every byte it sends.

```
 CR1 (rw)  bit 6  SPE   peripheral enable
 SR  (r)   bit 0  RXNE  a received byte is in DR (cleared by reading DR)
           bit 1  TXE   DR can accept the next byte (cleared by writing DR)
           bit 7  BSY   a transfer is in progress
 DR  (rw)  write: byte to send; read: byte received
```

```c
void spi_enable(spi_regs_t *s);   /* set SPE without disturbing other CR1 bits */

/* Full duplex: send n bytes from tx (0xFF for each byte if tx is NULL), store the n received
 * bytes in rx (discard them if rx is NULL). Every wait is bounded by max_polls reads of SR.
 * Returns false on a timeout (the transfer is abandoned). Waits for BSY to clear at the end. */
bool spi_transfer(spi_regs_t *s, const uint8_t *tx, uint8_t *rx, size_t n, uint32_t max_polls);
```

## Constraints
- Write `DR` only when `TXE` is set, and read `DR` only when `RXNE` is set. The simulated
  peripheral in the test records any violation.
- Read `DR` once per byte, even when `rx` is NULL, or `RXNE` stays set and the next byte overruns.
- Use only `mmio_read`/`mmio_write`.

**Expected complexity:** O(n) bus transfers.

## Follow-ups
- Why must the driver read every received byte, even when it only wants to send?
- How would you speed this up? (Write the next byte as soon as `TXE` rises; then DMA.)
- What changes if this runs with interrupts, or with an RTOS?

<details><summary>Hint 1</summary>

Write a helper `static bool wait_flag(spi_regs_t *s, uint32_t mask, bool set, uint32_t max_polls)`
that polls `SR` up to `max_polls` times.
</details>
<details><summary>Hint 2</summary>

Per byte: wait `TXE`, write `DR`, wait `RXNE`, read `DR`. After the loop, wait for `BSY` to clear.
</details>
<details><summary>Hint 3</summary>

`spi_enable` is a read-modify-write of `CR1`: read it once, OR in `SPE`, and write it once.
</details>
