# 03 · Core · Watchpoint hunt: who corrupts the gain?

**Type:** debugger hunt · **Time:** 15-20 min

A motor configuration block, `g_cfg` in [`test.c`](test.c), is updated by five scheduled jobs
through a byte-wide "register" interface, `poke(offset, value)`. The motor's `gain` starts at
1.5 and should never change, but after a while it's 0.55. Reading 200 iterations of a
pseudo-randomly scheduled job table by hand isn't an option. Make the hardware tell you.

Find:

1. the **job function** that first changes `g_cfg.gain` (not `poke`: who called it?)
2. the scheduler's loop **iteration** `i` at that moment
3. the byte **offset** it wrote

```
function <name>
iteration <i>
offset <n>
```

Write them in [`answer.txt`](answer.txt), then explain the bug to yourself.

```sh
gdb build/debug/ex_00_gdb_essentials_03_core_watchpoint_hunt
ctest --preset debug -L exercise -R watchpoint_hunt --output-on-failure
```

This is the classic memory-corruption technique on embedded targets too. Cortex-M cores have 2
to 4 hardware watchpoint comparators (the DWT unit), so `watch` works over a debug probe at full
speed.

<details><summary>Hint 1</summary>

`g_cfg.gain` is set to 1.5 *at the start of the test*. Put the watchpoint after that, or you'll
stop at the initialisation: `break run_scheduler`, `run`, then `watch g_cfg.gain`.
</details>
<details><summary>Hint 2</summary>

When the watchpoint fires, you're inside `poke`. `bt` shows the callers, and `up` (or `frame 1`,
`frame 2`) lets you print their locals and arguments.
</details>
<details><summary>Hint 3</summary>

`gain` occupies bytes 16-19 of the struct (`p &g_cfg.gain` and `p &g_cfg` confirm it, or
`p (char*)&g_cfg.gain - (char*)&g_cfg`). Which job writes there, and why does its offset table
disagree with the struct?
</details>
