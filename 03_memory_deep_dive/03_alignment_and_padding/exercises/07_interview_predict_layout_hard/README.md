# 07 · Interview · Predict the output: unions, flexible arrays, `_Alignas`

**Type:** predict the output · **Time:** 10 min

x86-64 Linux. Write each printed number on its own line in [`answer.txt`](answer.txt).

```c
struct S1 { uint8_t a; uint64_t b; uint8_t c; };
struct S2 { uint8_t a; uint8_t c; uint64_t b; };
union  U  { uint8_t bytes[5]; uint32_t word; };
struct S3 { uint16_t len; uint8_t data[]; };            /* flexible array member */
struct S4 { uint8_t tag; _Alignas(16) uint8_t blob[4]; };
struct S5 { struct S2 inner[2]; uint8_t z; };

printf("%zu\n", sizeof(struct S1));          /* 1 */
printf("%zu\n", sizeof(struct S2));          /* 2 */
printf("%zu\n", sizeof(union U));            /* 3 */
printf("%zu\n", _Alignof(union U));          /* 4 */
printf("%zu\n", sizeof(struct S3));          /* 5 */
printf("%zu\n", offsetof(struct S4, blob));  /* 6 */
printf("%zu\n", sizeof(struct S4));          /* 7 */
printf("%zu\n", sizeof(struct S5));          /* 8 */
```

<details><summary>Hint 1</summary>

A union is as large as its largest member, rounded up to its strictest alignment.
</details>
<details><summary>Hint 2</summary>

A flexible array member contributes nothing to `sizeof`. You allocate
`sizeof(struct S3) + n` bytes.
</details>
<details><summary>Hint 3</summary>

`_Alignas(16)` on a member raises the whole struct's alignment to 16, so the tail padding grows
too.
</details>
