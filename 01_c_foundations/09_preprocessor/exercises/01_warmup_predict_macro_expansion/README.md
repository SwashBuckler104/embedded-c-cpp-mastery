# 01 · Warm-up · Predict the output: macro expansion

**Type:** predict the output · **Time:** 10 min

Expand each macro by hand (pure text substitution), then evaluate. Write the printed values in
[`answer.txt`](answer.txt), one per line.

```c
#define DOUBLE(x) x + x
#define TRIPLE(x) (3 * (x))
#define SQ(x) ((x) * (x))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define HALF(x) ((x) / 2)
#define NEG(x) -x

int i = 3, j = 3;

printf("%d\n", DOUBLE(2) * 10);        /* 1 */
printf("%d\n", TRIPLE(1 + 1));         /* 2 */
printf("%d\n", SQ(2 + 1));             /* 3 */
printf("%d\n", 36 / SQ(3));            /* 4 */
printf("%d\n", MAX(i++, 2));           /* 5 */
printf("%d\n", i);                     /* 6 */
printf("%d\n", HALF(7.0) > 3 ? 1 : 0); /* 7 */
printf("%d\n", NEG(j - 5));            /* 8 */
printf("%d\n", SQ(SQ(2)));             /* 9 */
```

```sh
ctest --preset debug -L exercise -R predict_macro_expansion --output-on-failure
```

<details><summary>Hint 1</summary>

`DOUBLE(2) * 10` becomes `2 + 2 * 10`.
</details>
<details><summary>Hint 2</summary>

`MAX(i++, 2)` becomes `((i++) > (2) ? (i++) : (2))`. The condition increments `i` once and the
chosen branch increments it again. That's well defined, because `?:` has a sequence point after
the condition.
</details>
<details><summary>Hint 3</summary>

`NEG(j - 5)` becomes `-j - 5`, not `-(j - 5)`. `HALF(7.0)` is 3.5, a `double`, because macros have
no types.
</details>
