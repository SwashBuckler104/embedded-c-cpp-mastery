# 04 · Core · Write the C for a Cortex-M4 listing

**Type:** implement · **Time:** 20-30 min

Two functions from firmware for which only the `.elf` survives, disassembled from
`arm-none-eabi-gcc 10 -O2 -mcpu=cortex-m4 -mthumb` output. Arguments arrive in `r0` (then
`r1`-`r3`), the result goes back in `r0`, and `bx lr` returns. Write C that behaves identically.

```c
int16_t  mystery_c(int32_t x);
uint32_t mystery_d(uint32_t x);
```

```asm
mystery_c:
        cmp     r0, #32768
        bge     .L3              @ signed >=
        cmn     r0, #32768       @ compare negative: flags of r0 + 32768
        blt     .L4              @ signed <
        sxth    r0, r0           @ sign-extend the low halfword
        bx      lr
.L3:    movw    r0, #32767
        bx      lr
.L4:    ldr     r0, .L6          @ load from the literal pool below
        bx      lr
.L6:    .word   -32768

mystery_d:
        ldr     r3, .L9
        umull   r3, r0, r3, r0   @ 32 x 32 -> 64-bit unsigned multiply: low in r3, high in r0
        lsrs    r0, r0, #1
        bx      lr
.L9:    .word   -1431655765      @ = 0xAAAAAAAB
```

**Expected complexity:** O(1).

## Follow-up
Why did the compiler emit a multiply instead of a `udiv` (which the M4 has)? What's special about
`0xAAAAAAAB`? (Exercise 06 builds this trick by hand.)

<details><summary>Hint 1</summary>

`cmn r0, #32768` sets the flags as if computing `r0 - (-32768)`, so `blt` means `r0 < -32768`. Three
paths, three results: this is a clamp.
</details>
<details><summary>Hint 2</summary>

`0xAAAAAAAB` is approximately 2^33 / 3. Taking the high 32 bits of `x * 0xAAAAAAAB` and shifting right
once more computes `floor(x * 0xAAAAAAAB / 2^33)`.
</details>
<details><summary>Hint 3</summary>

Check your C by cross-compiling it (`arm-none-eabi-gcc -O2 -mcpu=cortex-m4 -mthumb -S`) if you have
the toolchain, or on Compiler Explorer.
</details>
