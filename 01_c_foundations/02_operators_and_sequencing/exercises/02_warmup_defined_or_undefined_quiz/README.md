# 02 · Warm-up · Quiz: defined, unspecified or undefined?

**Type:** quiz · **Time:** 10 min

For each statement (in C17, with `int i = 1, j = 2, a[4] = {0}; int *p = a;` and functions
`f()`, `g()` that print something), answer:

- `defined`: one possible result, guaranteed.
- `unspecified`: the program is valid, but the standard allows more than one order or result.
- `undefined`: undefined behaviour; anything may happen.

| # | Statement |
|---|---|
| 1 | `i = i + 1;` |
| 2 | `i = i++ + 1;` |
| 3 | `a[i] = i++;` |
| 4 | `int x = f() + g();` (which prints first?) |
| 5 | `i++ && i++;` |
| 6 | `int x = (i++, i++);` |
| 7 | `printf("%d %d\n", i++, i);` |
| 8 | `*p++ = j++;` |
| 9 | `i = (j = 3) + (j = 4);` |
| 10 | `i += 1, j += i;` |
| 11 | `int x = i++ ? i : 0;` |
| 12 | `a[i++] = a[j++];` |

Write one line per statement in [`answer.txt`](answer.txt), formatted like `1 defined`. The test
stores hashes, so it won't reveal the answers.

<details><summary>Hint 1</summary>

The rule: between two sequence points (C11 says "unsequenced"), an object may be modified at
most once, and if it's modified, it may only be read to compute its new value.
</details>
<details><summary>Hint 2</summary>

`&&`, `||`, `?:` (after the condition) and the comma operator sequence their left operand
before their right. The commas separating function arguments don't.
</details>
<details><summary>Hint 3</summary>

Function calls are never interleaved, but the order in which `f()` and `g()` run is
unspecified. That's not undefined: the program is valid.
</details>
