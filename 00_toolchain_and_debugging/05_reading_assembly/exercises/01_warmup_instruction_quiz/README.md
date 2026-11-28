# 01 · Warm-up · Quiz: what does each instruction do?

**Type:** quiz · **Time:** 10 min

Instructions you'll meet in almost every listing, x86-64 (AT&T syntax, as GCC prints it:
`op source, destination`) and Arm Thumb-2 (`op destination, sources`). Match each one to its
meaning.

| # | Instruction |
|---|---|
| 1 | `movl 4(%rdi), %eax` |
| 2 | `leaq (%rdi,%rsi,2), %rax` |
| 3 | `movzbl %al, %eax` |
| 4 | `cmpq %rsi, %rdi` then `jne .L7` |
| 5 | `xorl %eax, %eax` |
| 6 | `ldr r2, [r3, #4]!` |
| 7 | `str r1, [r0]` |
| 8 | `bl sensor_read` |
| 9 | `bx lr` |
| 10 | `push {r4, lr}` |
| 11 | `cbz r1, .L6` |
| 12 | `sxth r0, r0` |

Meanings:

- **a**: return from a function (branch to the return address in the link register)
- **b**: load the 32-bit value at address `rdi + 4` into `eax`
- **c**: compute the address `rdi + rsi * 2` into `rax`, without touching memory
- **d**: set `eax` to zero (a short encoding that also breaks dependencies)
- **e**: call a function, saving the return address in `lr`
- **f**: branch to `.L6` if `r1` is zero
- **g**: zero-extend a byte to 32 bits
- **h**: store `r1` to the address in `r0`
- **i**: sign-extend the low 16 bits of `r0` to 32 bits
- **j**: save a callee-saved register and the return address on the stack
- **k**: load the word at `r3 + 4` and write `r3 + 4` back to `r3` (pre-indexed with writeback)
- **l**: compare two registers and loop back while they differ

Write one line per instruction in [`answer.txt`](answer.txt), formatted like `1 b`.

<details><summary>Hint 1</summary>

In AT&T syntax, `disp(base, index, scale)` means `base + index * scale + disp`. `lea` computes
that address and stops. `mov` goes to memory.
</details>
<details><summary>Hint 2</summary>

In Arm syntax, `[r3, #4]!` updates `r3` first (pre-index with writeback), and `[r3], #4` would
load from `r3` and then add 4 (post-index).
</details>
<details><summary>Hint 3</summary>

`bl` sets `lr` to the return address. A function that calls others must save `lr` (`push {..., lr}`)
and typically returns with `pop {..., pc}` instead of `bx lr`.
</details>
