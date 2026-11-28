# 07 · Interview · Predict the output: side effects and short-circuiting

**Type:** predict the output · **Time:** 10 min

Write the printed values in [`answer.txt`](answer.txt), one line per `printf`. One of the
eight lines has undefined behaviour: for that line, write the single word `undefined`.

```c
int i = 0, j = 0, k;

if (i++ || j++) { }
printf("%d %d\n", i, j);                 /* 1 */

if (i++ || j++) { }
printf("%d %d\n", i, j);                 /* 2 */

if (--i && j--) { }
printf("%d %d\n", i, j);                 /* 3 */

k = (i++, j++, i + j);
printf("%d %d %d\n", i, j, k);           /* 4 */

k = i > j ? i++ : j++;
printf("%d %d %d\n", i, j, k);           /* 5 */

int n = 4, loops = 0;
while (n-- > 0) loops++;
printf("%d %d\n", loops, n);             /* 6 */

n = 4; loops = 0;
while (--n > 0) loops++;
printf("%d %d\n", loops, n);             /* 7 */

int a[3] = {10, 20, 30};
int *p = a;
k = *p++ + *p;
printf("%d %td\n", k, p - a);            /* 8 */
```

```sh
ctest --preset debug -L exercise -R predict_side_effects --output-on-failure
```

<details><summary>Hint 1</summary>

`||` stops as soon as the left side is true. `&&` stops as soon as the left side is false. The
postfix `++` yields the old value.
</details>
<details><summary>Hint 2</summary>

Only the chosen arm of `?:` is evaluated.
</details>
<details><summary>Hint 3</summary>

Look for an expression that modifies a variable and also reads it somewhere else, with no
sequence point in between. The test doesn't run that line.
</details>
