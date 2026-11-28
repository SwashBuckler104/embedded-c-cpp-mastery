# 04 · Core · Find the bug: the moving-average filter that eats its own index

**Type:** find the bug · **Time:** 15 min

An 8-sample moving average smooths an ADC channel. After exactly eight samples the output goes
wrong, and on the target the filter occasionally "resets" itself. UBSan aborts with
`index 8 out of bounds for type 'int16_t [8]'`.

```c
#define MAVG_WINDOW 8
typedef struct {
    int16_t samples[MAVG_WINDOW];
    uint8_t next;      /* index of the slot to overwrite next */
    uint8_t count;     /* samples seen, saturating at MAVG_WINDOW */
    int32_t sum;       /* running sum of the samples in the window */
} mavg_t;

void mavg_init(mavg_t *m);
/* Add x; return the mean (truncated toward zero) of the last min(count, WINDOW) samples. */
int16_t mavg_push(mavg_t *m, int16_t x);
```

Fix [`exercise.c`](exercise.c).

## Why ASan stays quiet
The overflowing write lands in `m->next`, the next field of the *same struct*. ASan only puts
red zones *between* objects, not between struct members, so it can't see this. UBSan's
`bounds` check knows the array type and catches it. Intra-object overflows like this one are
why embedded code still gets memory corruption with ASan in CI.

<details><summary>Hint 1</summary>

Trace `next` through eight pushes. Which value is it when the ninth push writes?
</details>
<details><summary>Hint 2</summary>

Compare `> MAVG_WINDOW` and `>= MAVG_WINDOW`.
</details>
<details><summary>Hint 3</summary>

Also check the running sum: when the window is full, the old sample in the slot must be
subtracted before it's overwritten.
</details>
