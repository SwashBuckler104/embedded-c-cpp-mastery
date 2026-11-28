# 02 · Warm-up · Enum to string with a checked lookup table

**Type:** implement · **Time:** 10 min

Diagnostics and logs need the name of a fault code. Write the table with designated
initialisers, so the order doesn't matter and a renumbered enum can't silently shift the
names, and make the lookup safe for any value, including values that aren't in the enum.

```c
typedef enum {
    FAULT_NONE = 0,
    FAULT_OVERCURRENT = 1,
    FAULT_OVERTEMP = 2,
    FAULT_UNDERVOLT = 3,
    /* 4..6 reserved */
    FAULT_ENCODER = 7,
    FAULT_WATCHDOG = 8,
    FAULT_COUNT
} fault_t;

const char *fault_name(fault_t f);   /* "none", "overcurrent", "overtemp", "undervolt",
                                        "encoder", "watchdog"; anything else: "unknown" */
```

## Constraints
- A table lookup, not a `switch`.
- Reserved values (holes) and out-of-range values, including negative ones cast to `fault_t`,
  return `"unknown"`.
- Never index outside the table (UBSan's `bounds` check and ASan are watching).

**Expected complexity:** O(1).

<details><summary>Hint 1</summary>

`static const char *const kNames[FAULT_COUNT] = { [FAULT_NONE] = "none", ... };`. The holes
are zero-initialised, which means NULL.
</details>
<details><summary>Hint 2</summary>

Convert to `unsigned` before the range check: `(unsigned)f >= FAULT_COUNT` also rejects
negative values in one comparison.
</details>
<details><summary>Hint 3</summary>

After the range check, return `kNames[f] ? kNames[f] : "unknown"`.
</details>
