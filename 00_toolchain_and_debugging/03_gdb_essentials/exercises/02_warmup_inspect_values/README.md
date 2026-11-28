# 02 · Warm-up · Inspect values the source doesn't show

**Type:** debugger hunt · **Time:** 10 min

[`test.c`](test.c) computes a sensor calibration at run time from a seed. You can't read the
values from the source, so stop the program at the right moment and look.

Find, when `calibration_done` is called:

1. `offset[3]` (decimal)
2. `gain_q8` (decimal)
3. `checksum` (hex, like `0x1a2b3c4d`)

Write them in [`answer.txt`](answer.txt):

```
offset3 <decimal>
gain_q8 <decimal>
checksum 0x<hex>
```

```sh
cmake --preset debug && cmake --build --preset debug
gdb build/debug/ex_00_gdb_essentials_02_warmup_inspect_values
(gdb) break calibration_done
(gdb) run
...
ctest --preset debug -L exercise -R inspect_values --output-on-failure
```

Adding a `printf` would also work, but on target hardware, rebuilding and reflashing to see one
value is slow. Being fluent at reading state in the debugger is the skill here.

<details><summary>Hint 1</summary>

At the breakpoint, `c` is a pointer parameter: `p c->offset[3]`, or `p *c` to see everything.
</details>
<details><summary>Hint 2</summary>

`p/x c->checksum` prints in hex, and `p/d` forces decimal.
</details>
<details><summary>Hint 3</summary>

Values are the same in every build of this repository: the arithmetic is fully defined and
doesn't depend on the compiler or optimisation level.
</details>
