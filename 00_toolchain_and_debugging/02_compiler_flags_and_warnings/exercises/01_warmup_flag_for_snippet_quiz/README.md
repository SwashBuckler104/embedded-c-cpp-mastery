# 01 · Warm-up · Quiz: which warning flag catches it?

**Type:** quiz · **Time:** 10 min

Each snippet compiles, and each has a bug or a smell that exactly one of the flags below
reports (verified with GCC 11 using `-Wall -Wextra -Wshadow -Wconversion -Wdouble-promotion
-Wcast-qual`. Clang 14 agrees, except that it needs `-Wimplicit-fallthrough` named explicitly
for snippet 11). Match them.

| # | Snippet |
|---|---|
| 1 | `float f(float x) { return x * 2.0; }` |
| 2 | `int f(int x) { if (x = 0) return 1; return 2; }` |
| 3 | `uint8_t f(int x) { return x; }` |
| 4 | `int count; int f(void) { int count = 0; return count; }` |
| 5 | `int f(void) { int a[4] = {0}; return a[4]; }` (at `-O2`) |
| 6 | `void f(const char *s) { char *p = (char *)s; p[0] = 0; }` |
| 7 | `int f(int a, unsigned b) { return a < b; }` |
| 8 | `typedef enum { A, B, C } e_t; int f(e_t e) { switch (e) { case A: return 1; case B: return 2; } return 0; }` |
| 9 | `int f(void) { int x; return x; }` |
| 10 | `void f(void) { printf("%d\n", 3.0); }` |
| 11 | `int f(int m) { int r = 0; switch (m) { case 0: r = 1; case 1: r += 2; break; } return r; }` |
| 12 | `int f(int a, int b) { return a; }` |

Flags:

| | | | |
|---|---|---|---|
| **a** `-Wshadow` | **b** `-Wconversion` | **c** `-Wsign-compare` | **d** `-Wformat` |
| **e** `-Wimplicit-fallthrough` | **f** `-Wuninitialized` | **g** `-Wunused-parameter` | **h** `-Wparentheses` |
| **i** `-Wswitch` | **j** `-Wdouble-promotion` | **k** `-Warray-bounds` | **l** `-Wcast-qual` |

Write one line per snippet in [`answer.txt`](answer.txt), formatted like `1 j`. Then try a few for
real: `echo '#include <stdint.h>' > s.c`, append a snippet, and run
`gcc -std=c17 -O2 -Wall -Wextra -c s.c`.

<details><summary>Hint 1</summary>

Clang reports snippet 3 as `-Wimplicit-int-conversion`, a sub-flag of `-Wconversion`. Snippet 1
also draws a float-conversion warning, but its root problem is the `double` constant.
</details>
<details><summary>Hint 2</summary>

Snippet 6 casts away `const`. No warning in `-Wall` or `-Wextra` complains about that: only
`-Wcast-qual` does.
</details>
<details><summary>Hint 3</summary>

Snippet 8 forgets an enum constant in a `switch` with no `default`. Snippet 11 forgets a
`break`.
</details>
