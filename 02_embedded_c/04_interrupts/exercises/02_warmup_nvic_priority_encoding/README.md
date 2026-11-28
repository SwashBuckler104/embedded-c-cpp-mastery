# 02 · Warm-up · Encode NVIC priorities

**Type:** implement · **Time:** 15-20 min

A Cortex-M3/M4 priority is an 8-bit field, but a device implements only its top `bits` bits
(STM32: 4, NXP Kinetis: 4, nRF52: 3). **Lower numbers mean higher priority.** The field is further
split by `PRIGROUP` (in `SCB->AIRCR`) into a *preemption* part (decides nesting) and a
*subpriority* part (only breaks ties among pending interrupts):

```
 8-bit priority byte, bits = 4:     [ p p p p | 0 0 0 0 ]   unimplemented low bits read as 0
 PRIGROUP = n: bits [7 : n+1] are preemption, bits [n : 0] are subpriority
 example PRIGROUP = 5, bits = 4:    [ P P | S S | 0 0 0 0 ]  2 preemption bits, 2 sub bits
```

Implement the CMSIS helpers for a device with `bits` implemented priority bits:

```c
/* Combine preemption and subpriority into the "bits"-wide priority value, as CMSIS
 * NVIC_EncodePriority does. Values too large for their field are masked. */
uint32_t nvic_encode(uint32_t prigroup, uint32_t preempt, uint32_t sub, uint32_t bits);
void     nvic_decode(uint32_t priority, uint32_t prigroup, uint32_t bits, uint32_t *preempt, uint32_t *sub);
uint8_t  nvic_ipr_byte(uint32_t priority, uint32_t bits);   /* the byte written to NVIC->IPR[n] */
```

`prigroup` is 0-7 (only the low 3 bits matter). The number of preemption bits is
`min(7 - prigroup, bits)`, and the number of subpriority bits is
`max(prigroup + bits - 7, 0)`, with the subpriority in the low bits of the encoded value.

**Expected complexity:** O(1).

<details><summary>Hint 1</summary>

`pre_bits = (7 - g) > bits ? bits : 7 - g;` and `sub_bits = (g + bits) < 7 ? 0 : g + bits - 7;`.
</details>
<details><summary>Hint 2</summary>

`encoded = ((preempt & ((1 << pre_bits) - 1)) << sub_bits) | (sub & ((1 << sub_bits) - 1))`.
</details>
<details><summary>Hint 3</summary>

The IPR byte puts the implemented bits at the top: `priority << (8 - bits)`. Writing priority 5
directly into an IPR byte on a 4-bit device actually sets priority 0 (`0x05 >> 4`), a classic bug.
</details>
