# 01 · Warm-up · Predict the output: struct sizes

**Type:** predict the output · **Time:** 5-10 min

x86-64 Linux (System V ABI): `int` is 4 bytes, `double` is 8 bytes with 8-byte alignment. Write
each printed number on its own line in [`answer.txt`](answer.txt).

```c
struct A { char c; int i; };
struct B { char c; double d; char e; };
struct C { double d; char c; char e; };
struct D { char c[3]; };
struct E { uint16_t s; uint8_t b; };
struct F { struct E e; uint8_t x; };

printf("%zu\n", sizeof(struct A));        /* 1 */
printf("%zu\n", sizeof(struct B));        /* 2 */
printf("%zu\n", sizeof(struct C));        /* 3 */
printf("%zu\n", sizeof(struct D));        /* 4 */
printf("%zu\n", sizeof(struct E));        /* 5 */
printf("%zu\n", sizeof(struct F));        /* 6 */
printf("%zu\n", offsetof(struct B, e));   /* 7 */
printf("%zu\n", _Alignof(struct C));      /* 8 */
```

<details><summary>Hint 1</summary>

Place each member at the next offset that is a multiple of its alignment. Then round the total
up to the largest alignment in the struct.
</details>
<details><summary>Hint 2</summary>

A nested struct is aligned to *its* alignment (here 2 for `struct E`), and keeps its own tail
padding inside.
</details>
<details><summary>Hint 3</summary>

On 32-bit x86 (i386 SysV), `double` inside a struct is only 4-byte aligned, so line 2 differs
there. Layout is an ABI property, not a C language one.
</details>
