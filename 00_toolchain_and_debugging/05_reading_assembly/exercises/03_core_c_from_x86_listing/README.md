# 03 · Core · Write the C for an x86-64 listing

**Type:** implement · **Time:** 25-35 min

You've been handed a binary with no source: only the disassembly of two functions, compiled by
GCC 11 for x86-64 at `-O2`. Work out what they compute, and write C that behaves identically. The
test compares your functions against the original's outputs for dozens of inputs.

```c
uint32_t mystery_a(uint32_t x);
size_t   mystery_b(const int16_t *v, size_t n, int16_t limit);
```

```asm
mystery_a:                       # x in edi, result in eax
        subl    $1, %edi
        movl    %edi, %eax
        shrl    %eax             # shift right by 1
        orl     %edi, %eax
        movl    %eax, %edi
        shrl    $2, %edi
        orl     %eax, %edi
        movl    %edi, %eax
        shrl    $4, %eax
        orl     %edi, %eax
        movl    %eax, %edx
        shrl    $8, %edx
        orl     %eax, %edx
        movl    %edx, %eax
        shrl    $16, %eax
        orl     %edx, %eax
        addl    $1, %eax
        ret

mystery_b:                       # v in rdi, n in rsi, limit in dx (16-bit)
        testq   %rsi, %rsi
        je      .L8
        leaq    (%rdi,%rsi,2), %rsi
        xorl    %r8d, %r8d
.L7:
        movzwl  (%rdi), %ecx
        movl    %ecx, %eax
        negw    %ax
        cmovs   %ecx, %eax       # if the negation is negative, keep the original
        cmpw    %dx, %ax
        setg    %al              # signed greater-than, as 0 or 1
        addq    $2, %rdi
        movzbl  %al, %eax
        addq    %rax, %r8
        cmpq    %rsi, %rdi
        jne     .L7
        movq    %r8, %rax
        ret
.L8:
        xorl    %r8d, %r8d
        movq    %r8, %rax
        ret
```

The test never passes `-32768` in `v` (look at what the listing does with it, and why the C
version needs care there too).

**Expected complexity:** O(1) and O(n).

<details><summary>Hint 1</summary>

`mystery_a`: after subtracting 1, each `x |= x >> k` step copies the highest set bit into every
lower position. Adding 1 then gives a power of two. Try `x = 5` by hand.
</details>
<details><summary>Hint 2</summary>

`mystery_b`: `negw` plus `cmovs` is a branch-free absolute value of a 16-bit number. `setg` turns a
signed comparison into 0 or 1, which is added to a counter in `r8`.
</details>
<details><summary>Hint 3</summary>

Compile your answer with `gcc -O2 -S -fno-asynchronous-unwind-tables -fcf-protection=none` and
compare. You'll probably get the same instructions.
</details>
