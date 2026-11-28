# 09 · Interview · Predict the output: signed meets unsigned

**Type:** predict the output · **Time:** 10 min

The classic interview snippets. Assume an LP64 Linux host (`int` 32 bits, `long` and `size_t`
64 bits). Write each printed line in [`answer.txt`](answer.txt).

```c
unsigned int a = 6;  int b = -20;
puts(a + b > 6 ? ">6" : "<=6");                              /* 1 */

int i = -1;  unsigned int u = 1;
puts(i < u ? "less" : "not less");                           /* 2 */

int8_t s8 = -1;  uint8_t u8 = 255;
puts(s8 == u8 ? "equal" : "different");                      /* 3 */

int32_t x = -1;  uint32_t y = 0xFFFFFFFF;
puts(x == y ? "equal" : "different");                        /* 4 */

long l = -1;
puts(l < 1u ? "less" : "not less");                          /* 5 */

uint16_t us = 0;
puts(us - 1 > 0 ? "positive" : "not positive");              /* 6 */

size_t len = 0;
puts(len - 1 > 0 ? "positive" : "not positive");             /* 7 */

puts(strlen("ab") - strlen("abc") > 0 ? "longer" : "shorter"); /* 8 */
```

GCC and Clang warn about most of these lines (`-Wsign-compare`). That is the lesson: with
`-Werror`, they never reach a code review.

```sh
ctest --preset debug -L exercise -R predict_signed_unsigned --output-on-failure
```

<details><summary>Hint 1</summary>

First promote (`int8_t`, `uint8_t`, `uint16_t` become `int`). Then, for mixed operands, the
usual arithmetic conversions decide: same rank means unsigned wins; a wider signed type that can
hold every unsigned value wins.
</details>
<details><summary>Hint 2</summary>

`size_t` is `unsigned long`, wider than `int`, so `len - 1` stays unsigned and wraps.
`uint16_t` is narrower than `int`, so `us - 1` is a negative `int`.
</details>
<details><summary>Hint 3</summary>

The safe way to compare string lengths is `strlen(s) > strlen(t)`, never by subtracting.
</details>
