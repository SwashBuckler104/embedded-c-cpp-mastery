# 01 · Warm-up · Predict the output: precedence and operators

**Type:** predict the output · **Time:** 10 min

Write what each line prints in [`answer.txt`](answer.txt), one value per line. Some of these
lines draw a warning under `-Wall`, which the test silences so you can see what they really
do.

```c
unsigned s = 0x06, a = 3, b = 5;
int i = 10;

printf("%u\n", s & 0x04 == 0x04);       /* 1 */
printf("%u\n", (s & 0x04) == 0x04);     /* 2 */
printf("%u\n", 1u << 2 + 1);            /* 3 */
printf("%u\n", a + b ? 100u : 200u);    /* 4 */
printf("%d\n", 1 + 2 * 3 % 4);          /* 5 */
printf("%d\n", !i + 1);                 /* 6 */
printf("%d\n", !!i);                    /* 7 */
printf("%d\n", a < b == 1);             /* 8 */
printf("%u\n", ~0u >> 28);              /* 9 */
printf("%d\n", (i++, i * 2));           /* 10 */
printf("%u\n", a | b & 1u);             /* 11 */
printf("%d\n", -i / 4 * 4);             /* 12 */
printf("%d\n", 7 > 3 > 1);              /* 13 */
```

```sh
ctest --preset debug -L exercise -R predict_precedence --output-on-failure
```

<details><summary>Hint 1</summary>

From tightest to loosest: postfix, unary (`! ~ ++ -- - * &`), `* / %`, `+ -`, `<< >>`,
`< <= > >=`, `== !=`, `&`, `^`, `|`, `&&`, `||`, `?:`, assignment, comma.
</details>
<details><summary>Hint 2</summary>

`==` binds tighter than `&`, and `+` binds tighter than `<<`. Both are historical accidents.
</details>
<details><summary>Hint 3</summary>

Comparisons yield an `int` 0 or 1, and they associate left to right, so `7 > 3 > 1` is
`(7 > 3) > 1`. Line 10's comma operator runs `i++` first, then yields `i * 2`.
</details>
