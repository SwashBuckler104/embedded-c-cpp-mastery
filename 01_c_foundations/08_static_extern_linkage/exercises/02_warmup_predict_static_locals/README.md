# 02 · Warm-up · Predict the output: static locals and shadowing

**Type:** predict the output · **Time:** 5 min

Write each printed number on its own line in [`answer.txt`](answer.txt).

```c
static int g = 5;

static int counter(void) { static int n = 10; return n++; }
static int fresh(void)   { int n = 10; return n++; }
static int shadow(void)  { static int g = 100; return ++g; }

printf("%d\n", counter());              /* 1 */
printf("%d\n", counter());              /* 2 */
printf("%d\n", fresh());                /* 3 */
printf("%d\n", fresh());                /* 4 */
printf("%d\n", shadow());               /* 5 */
printf("%d\n", g);                      /* 6 */
printf("%d\n", shadow());               /* 7 */
printf("%d\n", counter() + counter());  /* 8 */
```

<details><summary>Hint 1</summary>

`static int n = 10;` inside a function runs its initialiser once, before `main`. It isn't an
assignment that runs on every call.
</details>
<details><summary>Hint 2</summary>

The `g` inside `shadow` is a different object that hides the file-scope `g`.
</details>
<details><summary>Hint 3</summary>

In line 8 the two calls happen in an unspecified order, but addition doesn't care.
</details>
