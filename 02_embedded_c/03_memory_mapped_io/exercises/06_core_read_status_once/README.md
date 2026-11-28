# 06 · Core · Read a status register exactly once

**Type:** implement · **Time:** 25-30 min

A UART's status register `SR` and data register `DR` have the side effects of STM32 USART
receivers:

| `SR` bit | Name | Meaning | Cleared by |
|---|---|---|---|
| 5 | `RXNE` | a byte is waiting in `DR` | reading `DR` |
| 3 | `ORE` | overrun: a byte arrived while `DR` was full and was lost | reading `SR`, then `DR` |
| 2 | `NE` | noise detected on the byte in `DR` | reading `SR`, then `DR` |
| 1 | `FE` | framing error on the byte in `DR` | reading `SR`, then `DR` |

```c
/* Poll once. Returns the byte (0-255) if a good byte was received, -1 if nothing arrived,
 * or -2 if a byte arrived with a framing or noise error (it's discarded and counted). An
 * overrun is counted, but the byte in DR is still good and is returned. */
int uart_rx_poll(uart_regs_t *u, uart_stats_t *stats);
```

## Constraints
- Read `SR` **once** per call, into a local, and decide everything from that snapshot. (Each
  read of a register with side effects can change it, and reading it twice can tear a decision
  in half.)
- Read `DR` **once**, and only if `SR` shows `RXNE` or any error, so the error flags clear.
  Never read `DR` when nothing is pending (on real hardware that can be harmless, or it can pop a
  stale byte).
- Use only `mmio_read`/`mmio_write`. The test models the hardware and counts accesses.

<details><summary>Hint 1</summary>

`uint32_t sr = mmio_read(&u->SR);` then test bits of `sr`, never `u->SR` again.
</details>
<details><summary>Hint 2</summary>

If `sr & (RXNE | ORE | NE | FE)`: read `DR` once. That completes the clear sequence for all the
error flags at the same time.
</details>
<details><summary>Hint 3</summary>

Order the decisions: count every error flag that's set, then return -2 for FE or NE, else the byte
if RXNE was set.
</details>
