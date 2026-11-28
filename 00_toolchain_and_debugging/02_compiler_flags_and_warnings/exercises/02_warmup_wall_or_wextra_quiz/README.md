# 02 · Warm-up · Quiz: on by default, `-Wall`, `-Wextra`, or neither?

**Type:** quiz · **Time:** 5-10 min

`-Wall` doesn't mean "all warnings", and some of the most useful ones need asking for by name.
For **GCC 11, compiling C**, say which group first turns each warning on:

- `default`: on even without any `-W` flag
- `wall`: enabled by `-Wall`
- `wextra`: enabled by `-Wextra` (and not by `-Wall`)
- `neither`: only when you name it

| # | Warning |
|---|---|
| 1 | `-Wshadow` |
| 2 | `-Wconversion` |
| 3 | `-Wsign-compare` |
| 4 | `-Wformat` |
| 5 | `-Wimplicit-fallthrough` |
| 6 | `-Wparentheses` |
| 7 | `-Wswitch` |
| 8 | `-Wdouble-promotion` |
| 9 | `-Wmissing-field-initializers` |
| 10 | `-Wtype-limits` |
| 11 | `-Wmisleading-indentation` |
| 12 | `-Wcast-qual` |
| 13 | `-Wsizeof-array-argument` |

Write one line per warning in [`answer.txt`](answer.txt), formatted like `1 neither`. You can
check most of them yourself with `gcc -Q -Wall --help=warnings -x c | grep -- -Wswitch` (and the
same with `-Wextra`), but for warnings that take a level, such as `-Wformat=1`, that listing is
ambiguous: the GCC manual's "Warning Options" page is the authority.

<details><summary>Hint 1</summary>

`-Wall` collects warnings about constructs that are almost always mistakes and easy to avoid.
`-Wextra` adds more that are sometimes noisy.
</details>
<details><summary>Hint 2</summary>

The two flags this repository adds by name, `-Wshadow` and `-Wconversion`, are in neither group.
That's why the course's build lists them explicitly.
</details>
<details><summary>Hint 3</summary>

`-Wsign-compare` is in `-Wall` for C++ but only `-Wextra` for C. `-Wsizeof-array-argument` is on
by default: it caught `sizeof` of an array parameter in the pointers lesson.
</details>
