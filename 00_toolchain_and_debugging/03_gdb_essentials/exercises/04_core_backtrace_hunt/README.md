# 04 · Core · Backtrace hunt: which sensor crashes the pipeline?

**Type:** debugger hunt · **Time:** 15 min

The sensor pipeline in [`test.c`](test.c) aborts with `fatal: scaled reading does not fit in 24
bits`. The message doesn't say which of the 12 sensors caused it. The crash only happens when
the environment variable `EMB_RUN_SUBJECT` is set, so the normal test run stays green.

Find:

1. the **function** that called `fatal`
2. the sensor's **index** in `g_sensors`
3. the sensor's **id** (decimal)
4. the **median** value that overflowed

```
function <name>
index <i>
id <decimal>
median <value>
```

```sh
gdb build/debug/ex_00_gdb_essentials_04_core_backtrace_hunt
(gdb) set environment EMB_RUN_SUBJECT=1
(gdb) run
...
ctest --preset debug -L exercise -R backtrace_hunt --output-on-failure
```

You can also capture a core dump (`ulimit -c unlimited`, run it, then `gdb <program> core`) and do
the same analysis after the fact, which is how field crashes on embedded Linux are diagnosed.

<details><summary>Hint 1</summary>

When `abort()` raises SIGABRT, GDB stops. `bt` shows a few libc frames on top. Look for the first
frame from `test.c`.
</details>
<details><summary>Hint 2</summary>

`frame N` selects a frame. `info args` and `info locals` show what that function had. In
`apply_filters`, `p *s` prints the whole sensor.
</details>
<details><summary>Hint 3</summary>

For the index, go to `process_all`'s frame and `p i`, or compute it from the pointer:
`p s - g_sensors`.
</details>
