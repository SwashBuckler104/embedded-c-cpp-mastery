# 07 · Interview · Predict the output: `#`, `##` and expansion order

**Type:** predict the output · **Time:** 10-15 min

Write each printed line in [`answer.txt`](answer.txt).

```c
#define VERSION 3
#define STR(x) #x
#define XSTR(x) STR(x)
#define CAT(a, b) a##b
#define XCAT(a, b) CAT(a, b)
#define REG(n) CAT(UART, n)
#define UART1 0x40011000
#define UART2 0x40004400
#define FOO FOO + 1          /* refers to itself */
#define TWICE(x) x x

printf("%s\n", STR(VERSION));             /* 1 */
printf("%s\n", XSTR(VERSION));            /* 2 */
printf("%s\n", STR(a   +   b));           /* 3 */
printf("%s\n", XSTR(CAT(V, ERSION)));     /* 4 */
printf("%X\n", REG(2));                   /* 5 */
printf("%s\n", XSTR(XCAT(UART, 1)));      /* 6 */
printf("%s\n", STR("hi"));                /* 7 */
printf("%s\n", XSTR(FOO));                /* 8 */
printf("%s\n", XSTR(TWICE(VERSION)));     /* 9 */
```

Bonus question (not tested): would `int FOO = 10;` compile after these definitions?

```sh
ctest --preset debug -L exercise -R predict_stringize --output-on-failure
```

<details><summary>Hint 1</summary>

`#x` and `a##b` act on the arguments *as written*, before any macro expansion of those
arguments. An argument that isn't next to `#` or `##` is fully expanded first. That's why the
two-level `XSTR`/`XCAT` trick exists.
</details>
<details><summary>Hint 2</summary>

Stringising collapses runs of whitespace to one space, and it escapes the quotes of string
literals inside the argument.
</details>
<details><summary>Hint 3</summary>

A macro is never expanded inside its own expansion, so `FOO` becomes `FOO + 1` and stops there.
In line 4, `CAT(V, ERSION)` is expanded *before* `STR` sees it, because `XSTR` takes it as a
plain argument. The pasted token `VERSION` is then rescanned and expanded too.
</details>
