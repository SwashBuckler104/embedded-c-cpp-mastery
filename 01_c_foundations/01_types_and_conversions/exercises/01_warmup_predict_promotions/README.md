# 01 · Warm-up · Predict the output: integer promotion

**Type:** predict the output · **Time:** 5-10 min

Assume an LP64 Linux host with GCC or Clang (`int` is 32 bits, `long` is 64 bits). Write what
each `printf` prints, one value per line, in [`answer.txt`](answer.txt). The test runs this
exact code and compares it with your answers.

```c
uint8_t a = 200, b = 100;
uint8_t m = 0x0F;
uint16_t s = 0xFFFF;
int8_t neg = -1;

printf("%d\n", a + b);                     /* 1 */
printf("%d\n", (uint8_t)(a + b));          /* 2 */
printf("%zu\n", sizeof(a + b));            /* 3 */
printf("%d\n", ~m);                        /* 4 */
printf("%d\n", (uint8_t)~m);               /* 5 */
printf("%d\n", s + 1);                     /* 6 */
printf("%d\n", (uint16_t)(s + 1));         /* 7 */
printf("%u\n", (unsigned)neg);             /* 8 */
printf("%d\n", (uint8_t)neg);              /* 9 */
printf("%zu\n", sizeof('a'));              /* 10 */
printf("%d\n", a / 3 * 3);                 /* 11 */
printf("%d\n", -7 / 2);                    /* 12 */
printf("%d\n", -7 % 2);                    /* 13 */
```

```sh
ctest --preset debug -L exercise -R predict_promotions --output-on-failure
```

<details><summary>Hint 1</summary>

Every operand narrower than `int` becomes an `int` before the operator runs. Results are only
cut down when they are cast or stored into a narrower type.
</details>
<details><summary>Hint 2</summary>

Converting to an unsigned type is "value modulo 2^N". `-1` becomes all ones in that width.
</details>
<details><summary>Hint 3</summary>

Since C99, integer division truncates toward zero, and `a % b` has the sign of `a`, so that
`(a / b) * b + a % b == a`.
</details>
