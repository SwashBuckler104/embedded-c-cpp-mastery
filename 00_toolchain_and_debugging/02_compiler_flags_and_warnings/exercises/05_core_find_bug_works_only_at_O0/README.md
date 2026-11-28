# 05 · Core · Find the bug: the overflow checks that vanish in release builds

**Type:** find the bug · **Time:** 15-20 min

A motor-controller library guards its arithmetic with three helper predicates. The developer
tested them in a Clang `-O0` build, where they "worked". In the release build (`-O2`), every
one of them always returns `false`, and the controller happily overflows. This exercise is
compiled with `-O2` (see the `EMB-COMPILE-OPTIONS` line in the source) so you see what release
firmware sees.

```c
bool add_overflows(int32_t a, int32_t b);   /* would a + b overflow int32_t? */
bool negate_overflows(int32_t x);           /* would -x overflow? */
bool doubling_overflows(int32_t x);         /* would 2 * x overflow? */
```

Find out why the checks disappear, and rewrite them so they're correct at every optimisation
level, with no undefined behaviour at all.

Things to try: `gcc -O2 -S exercise.c -o -` (look for the function bodies), and run the test
under `--preset asan-ubsan`.

<details><summary>Hint 1</summary>

Each check first *performs* the overflowing operation and then inspects the result. What does the
C standard say about signed overflow?
</details>
<details><summary>Hint 2</summary>

Signed overflow is undefined behaviour, so the compiler may assume it never happens. Then
`a + b < a` with `b > 0` "can't" be true, and the whole function folds to `return false`. GCC
does this even at `-O0` for some patterns. UBSan reports the overflow at run time.
</details>
<details><summary>Hint 3</summary>

Compare against the limits *before* operating: `b > 0 ? a > INT32_MAX - b : a < INT32_MIN - b`,
`x == INT32_MIN`, and `x > INT32_MAX / 2 || x < INT32_MIN / 2`. Or use
`__builtin_add_overflow` (GCC, Clang) or C23 `ckd_add`.
</details>
