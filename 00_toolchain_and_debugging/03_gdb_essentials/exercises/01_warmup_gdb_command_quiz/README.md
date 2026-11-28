# 01 · Warm-up · Quiz: which GDB command does it?

**Type:** quiz · **Time:** 5-10 min

Match each task with the GDB command that does it.

| # | Task |
|---|---|
| 1 | stop every time `motor_update` is called |
| 2 | stop when the global `g_mode` changes value |
| 3 | show the chain of calls that led to the current line |
| 4 | run until the current function returns, and print its return value |
| 5 | execute the next source line, stepping over calls |
| 6 | execute the next source line, stepping into calls |
| 7 | print 16 bytes at address `buf` in hex |
| 8 | print `status` in hexadecimal |
| 9 | stop at line 120 only when `i == 37` |
| 10 | move to the caller's stack frame to inspect its locals |
| 11 | print `speed` automatically every time execution stops |
| 12 | show the CPU registers |

Commands:

| | | | |
|---|---|---|---|
| **a** `bt` | **b** `next` | **c** `step` | **d** `finish` |
| **e** `break motor_update` | **f** `watch g_mode` | **g** `x/16xb buf` | **h** `p/x status` |
| **i** `break 120 if i == 37` | **j** `up` | **k** `display speed` | **l** `info registers` |

Write one line per task in [`answer.txt`](answer.txt), formatted like `1 e`. Then try each one on
`examples/debug_session.c`, as described in its header comment.

<details><summary>Hint 1</summary>

`next` and `step` differ only at a function call: `step` goes into it.
</details>
<details><summary>Hint 2</summary>

`x` examines memory: `x/<count><format><size> address`, for example `x/4xw` is 4 words in hex.
`p/x` formats a single *value*.
</details>
<details><summary>Hint 3</summary>

`up` and `down` move between frames of the backtrace. `frame 2` jumps straight to frame 2.
</details>
