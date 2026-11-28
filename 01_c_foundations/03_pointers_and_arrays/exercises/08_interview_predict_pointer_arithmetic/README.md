# 08 · Interview · Predict the output: pointer arithmetic and byte views

**Type:** predict the output · **Time:** 10 min

Assume a little-endian LP64 host (x86-64, or AArch64 in its normal little-endian mode). Write
each printed line in [`answer.txt`](answer.txt), exactly as `printf` prints it (hex in
upper case with the `0x` prefix, as in the format strings).

```c
uint32_t w[4] = {0x11223344, 0x55667788, 0x99AABBCC, 0xDDEEFF00};
uint8_t *b = (uint8_t *)w;   /* character types may inspect any object's bytes */
uint32_t *p = w;
uint32_t (*pa)[4] = &w;

printf("%u\n", (unsigned)((uintptr_t)(p + 1) - (uintptr_t)p));        /* 1 */
printf("%u\n", (unsigned)((uintptr_t)(pa + 1) - (uintptr_t)pa));      /* 2 */
printf("%u\n", (unsigned)((uintptr_t)(b + 1) - (uintptr_t)b));        /* 3 */
printf("0x%02X\n", b[0]);                                             /* 4 */
printf("0x%02X\n", b[5]);                                             /* 5 */
printf("0x%08X\n", (unsigned)*(p + 2));                               /* 6 */
printf("%d\n", (int)(&w[3] - &w[1]));                                 /* 7 */
printf("%d\n", (int)((uint8_t *)&w[3] - (uint8_t *)&w[1]));           /* 8 */
printf("0x%02X\n", *(b + sizeof w - 1));                              /* 9 */
```

<details><summary>Hint 1</summary>

Pointer `+ 1` moves by the size of the pointed-to type. What is the pointed-to type of `pa`?
</details>
<details><summary>Hint 2</summary>

Little-endian: the least significant byte of each word is stored at the lowest address.
</details>
<details><summary>Hint 3</summary>

Subtracting two pointers gives a count of *elements of the pointer's type*.
</details>

## Follow-ups
- Which of these lines change on a big-endian machine?
- Is `*(uint32_t *)(b + 1)` allowed? (No. It's misaligned, and on Cortex-M0 it faults. See
  `03_memory_deep_dive/03_alignment_and_padding`.)
