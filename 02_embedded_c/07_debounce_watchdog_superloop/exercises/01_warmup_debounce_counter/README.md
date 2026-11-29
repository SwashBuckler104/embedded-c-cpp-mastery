# 01 · Warm-up · A counter debouncer with edge events

**Type:** implement · **Time:** 15 min

Sample a button every millisecond from a timer tick, and report a clean state plus press and
release *events*, each exactly once per physical action.

```c
typedef enum { DB_NONE, DB_PRESSED, DB_RELEASED } db_event_t;
typedef struct { bool stable; uint8_t count; uint8_t threshold; } debounce_t;

void       db_init(debounce_t *d, uint8_t threshold_ms, bool initial);
db_event_t db_update(debounce_t *d, bool raw);   /* call every 1 ms with the raw pin level */
```

## Rules
- The stable state changes only after `threshold` **consecutive** samples that disagree with it.
  A single agreeing sample resets the count.
- `db_update` returns `DB_PRESSED` or `DB_RELEASED` on the sample where the stable state changes,
  and `DB_NONE` otherwise.
- `pressed` means `raw == true` (active high, after any inversion the driver does).

**Expected complexity:** O(1) per sample, 2 bytes of state.

<details><summary>Hint 1</summary>

If `raw == stable`, reset the count. Otherwise increment it, and flip when it reaches the threshold.
</details>
<details><summary>Hint 2</summary>

Reset the count after flipping, so the next change needs a full run of samples again.
</details>
<details><summary>Hint 3</summary>

A threshold of 0 or 1 means "no filtering": flip on the first disagreeing sample.
</details>
