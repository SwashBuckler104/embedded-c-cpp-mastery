# 04 · Core · Find the bug: the status line that overflows its buffer

**Type:** find the bug · **Time:** 15-20 min

A telemetry task formats a status line for each motor into a caller-supplied buffer:

```c
typedef struct { const char *name; int32_t rpm; int32_t current_ma; uint8_t fault; } motor_status_t;

/* Writes "name rpm=<rpm> I=<mA>mA fault=<n>" into buf (always NUL-terminated).
 * Returns true if the whole line fit, false if it was truncated. */
bool format_status(char *buf, size_t size, const motor_status_t *st);
```

It uses the textbook `pos += snprintf(buf + pos, size - pos, ...)` pattern. It worked for
months, until someone configured a motor with a long name. Now the device reboots
intermittently, and ASan reports a `heap-buffer-overflow` WRITE inside `vsnprintf`. Find the
bug in [`exercise.c`](exercise.c) and fix it.

Run under ASan: `ctest --preset asan-ubsan -L exercise -R log_line_overflow --output-on-failure`

<details><summary>Hint 1</summary>

What does `snprintf` return when the output doesn't fit?
</details>
<details><summary>Hint 2</summary>

It returns the length the output *would* have had. After a truncation, `pos` is larger than
`size`, so `size - pos` wraps around to an enormous `size_t`, and the next `snprintf` believes
it has almost 2^64 bytes of room.
</details>
<details><summary>Hint 3</summary>

After each call, check `n < 0 || (size_t)n >= size - pos`. If so, the buffer is full (and
already terminated by `snprintf`): stop and return false. Or format the whole line with a
single `snprintf` call and compare its return value with `size` once.
</details>
