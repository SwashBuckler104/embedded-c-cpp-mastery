# 04 · Core · Find the bug: the mode that can only ever go up

**Type:** find the bug · **Time:** 10-15 min

A motor driver's control register packs several fields:

```
 CR (rw):  bits 0-1 MODE (0 off, 1 coast, 2 brake, 3 drive)
           bits 4-7 CURRENT_LIMIT (0-15, 0.5 A per step)
           bit  8   ENABLE
```

```c
void drv_set_mode(drv_regs_t *d, uint32_t mode);       /* 0..3 */
void drv_set_current(drv_regs_t *d, uint32_t steps);   /* 0..15 */
```

Bench tests set a mode once and pass. In the field, switching from "drive" (3) to "coast" (1)
leaves the motor driving, and lowering the current limit doesn't lower it. Find the bug in
[`exercise.c`](exercise.c).

<details><summary>Hint 1</summary>

What does `CR |= value << shift` do to bits that are already 1?
</details>
<details><summary>Hint 2</summary>

OR can only set bits. 3 (binary 11) OR 1 (binary 01) is still 3.
</details>
<details><summary>Hint 3</summary>

Clear the field, then insert: `CR = (CR & ~MASK) | ((value << POS) & MASK)`. Mask the value too, so
an out-of-range argument can't spill into neighbouring fields.
</details>
