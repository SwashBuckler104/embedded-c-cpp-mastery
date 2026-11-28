# 06 · Core · Find the bug: the mode byte from the wire

**Type:** find the bug · **Time:** 15 min

A motor controller receives its operating mode as one byte over CAN and looks up the mode's
current limit in a table:

```c
typedef enum { MODE_IDLE, MODE_TORQUE, MODE_VELOCITY, MODE_POSITION, MODE_COUNT } drive_mode_t;

/* Returns the current limit in mA for a received mode byte, or 0 to refuse an unknown mode. */
uint16_t current_limit_for(uint8_t wire_mode);
```

A fuzz test against the CAN handler produced garbage limits, and under ASan a
`global-buffer-overflow` READ. The table and the enum match, and a `_Static_assert` proves
it. Find the bug in [`exercise.c`](exercise.c).

<details><summary>Hint 1</summary>

The cast `(drive_mode_t)wire_mode` compiles for every byte value. Does it make the value a valid
mode?
</details>
<details><summary>Hint 2</summary>

An enum type can hold any value of its underlying integer type, not just the listed
constants. A cast converts, it never validates.
</details>
<details><summary>Hint 3</summary>

Validate at the boundary, before converting: `if (wire_mode >= MODE_COUNT) return 0;`. Treat
every value from outside the program (wire, file, register) as untrusted until it's been
range-checked.
</details>
