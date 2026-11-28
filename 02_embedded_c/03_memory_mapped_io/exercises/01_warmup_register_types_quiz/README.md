# 01 · Warm-up · Quiz: the right access for each register type

**Type:** quiz · **Time:** 10 min

Datasheets label each register field with an access type. For each task, pick the correct C
statement. `FLAG`, `PIN5` and `MODE_Msk` are single-bit or field masks, and `r` points to the
register block.

| # | Register / task |
|---|---|
| 1 | `SR` is **rc_w1** (write 1 to clear). Acknowledge only `FLAG`. |
| 2 | `SR` is **rc_w0** (write 0 to clear, writing 1 has no effect). Acknowledge only `FLAG`. |
| 3 | `BSRR` is **write-only**: bits 0-15 set pins, bits 16-31 reset pins. Drive pin 5 high. |
| 4 | Same `BSRR`: drive pin 5 low. |
| 5 | `ODR` is **rw**, but an ISR also writes other pins of it. Toggle pin 5 safely without masking interrupts (no `BSRR`, Cortex-M3 with bit-banding). |
| 6 | `DR` is **rc_r** (reading pops the RX FIFO). Get one received byte for two uses. |
| 7 | `CR` is **rw**. Change the 3-bit `MODE` field to 2. |
| 8 | `CR` is **write-only** (reads return 0). Set `ENABLE` without losing the other configured bits. |

Statements:

- **a**: `r->CR = (r->CR & ~MODE_Msk) | (2u << MODE_Pos);`
- **b**: `r->BSRR = PIN5 << 16;`
- **c**: `r->SR = ~FLAG;`
- **d**: `r->SR = FLAG;`
- **e**: `shadow |= ENABLE; r->CR = shadow;`
- **f**: `r->BSRR = PIN5;`
- **g**: `uint8_t b = (uint8_t)r->DR;` then use `b` twice
- **h**: write 0 or 1 to the bit-band alias word of `ODR` bit 5

Write one line per task in [`answer.txt`](answer.txt), formatted like `1 a`.

<details><summary>Hint 1</summary>

`r->SR |= FLAG` reads the register first. On an rc_w1 register that writes back 1 for *every*
pending flag and clears them all.
</details>
<details><summary>Hint 2</summary>

On rc_w0, writing 1 means "leave this flag alone", so all bits except the one to clear must be 1.
</details>
<details><summary>Hint 3</summary>

A read-modify-write of a write-only register reads junk. Keep a RAM shadow of what was last written.
</details>
