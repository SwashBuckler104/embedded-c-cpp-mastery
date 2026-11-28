# 05 · Core · Find the bug: the error counters that don't count

**Type:** find the bug · **Time:** 15 min

A CAN receive handler validates each frame with three independent checks and keeps a counter
per failure type for the diagnostics service:

```c
typedef struct { uint32_t frames, bad_id, bad_dlc, bad_crc; } rx_stats_t;
typedef struct { uint16_t id; uint8_t dlc; uint8_t data[8]; uint8_t crc; } can_frame_t;

/* Count the frame, run all three checks (each check bumps its own counter on
 * failure), and return true only if all three passed. */
bool rx_validate(const can_frame_t *f, rx_stats_t *s);
```

Field reports show `bad_crc` stuck at 0 on a link that is known to have CRC errors, and the
counters don't add up. The checks themselves are correct. Find the bug in
[`exercise.c`](exercise.c) and fix it.

<details><summary>Hint 1</summary>

When does the right operand of `&&` run?
</details>
<details><summary>Hint 2</summary>

`check_id(f, s) && check_dlc(f, s) && check_crc(f, s)` stops at the first failure, so later
checks (and their counters) never run for that frame.
</details>
<details><summary>Hint 3</summary>

Call each check in its own statement and combine the results afterwards, or combine them with
`&`, which evaluates both operands (the operands are `bool`, so the result is still 0 or 1).
Separate statements are clearer.
</details>
