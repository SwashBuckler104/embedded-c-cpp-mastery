# 06 · Interview · Write a polled UART driver from a register map

**Type:** implement · **Time:** 30-40 min

A common whiteboard task: "Here is the register map from the datasheet. Write init, putc and
getc." The register block is given in [`api.h`](api.h):

| Offset | Register | Bits |
|---|---|---|
| 0x00 | `SR` (status, read-only to software) | bit 7 `TXE` transmit data register empty · bit 5 `RXNE` receive data ready · bit 3 `ORE` overrun |
| 0x04 | `DR` (data) | bits 7:0 data. Reading DR clears RXNE, and reading SR then DR clears ORE |
| 0x08 | `BRR` (baud rate) | divider = round(pclk / baud) |
| 0x0C | `CR1` (control) | bit 13 `UE` enable · bit 3 `TE` transmitter · bit 2 `RE` receiver |

```c
/* Disable (CR1 = 0), program BRR with round(pclk_hz / baud), then CR1 = UE | TE | RE.
 * Returns false (and touches nothing) if baud == 0 or the divider is 0 or > 0xFFFF. */
bool uart_init(uart_regs_t *u, uint32_t pclk_hz, uint32_t baud);
/* Wait (bounded, calling tick() between polls) for TXE, then write c to DR. */
bool uart_putc(uart_regs_t *u, uint8_t c, uint32_t max_polls, void (*tick)(void));
/* Non-blocking: -1 if no data. -2 on overrun (after clearing it with the SR-then-DR read
 * sequence). Otherwise the received byte 0..255. */
int uart_getc(uart_regs_t *u);
```

## Constraints
- Every hardware access goes through the `volatile` struct members.
- Read `SR` once per decision into a local. Don't test bits against several separate reads.
- Integer-only rounding: `(pclk + baud / 2) / baud`. Watch for overflow of `pclk + baud/2`.

<details><summary>Hint 1</summary>

The order in init matters. Configure while disabled, enable last.
</details>
<details><summary>Hint 2</summary>

`pclk_hz + baud / 2` can't overflow for realistic clocks, but `uint64_t` arithmetic makes it
obviously safe.
</details>
<details><summary>Hint 3</summary>

For getc, read `SR` into `sr`. If `ORE` is set, read `DR` (the value is discarded with
`(void)u->DR;`) and return -2. If `RXNE` is set, return `(int)(u->DR & 0xFFu)`.
</details>

## Follow-ups
- Why must `SR` be `volatile` even though this code never writes it?
- What changes if TX is interrupt-driven? (A ring buffer, TXE interrupt enable, critical
  sections. See `02_embedded_c` and `04_concurrency_and_rtos`.)
- `(void)u->DR;` performs a read. Would `(void)DR_copy;` of a non-volatile copy? Why does that
  matter?
