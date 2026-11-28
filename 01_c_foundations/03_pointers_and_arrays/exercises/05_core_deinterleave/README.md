# 05 · Core · De-interleave a DMA scan buffer

**Type:** implement · **Time:** 20 min

An ADC in scan mode with DMA writes samples *interleaved* by channel:

```
in:  [c0 c1 c2][c0 c1 c2][c0 c1 c2] ...    frames = 3 here, channels = 3
      frame 0   frame 1   frame 2
```

Copy every sample of channel `ch` into `out` (which has room for `frames` samples). Return the
number of samples written. If `channels == 0` or `ch >= channels`, write nothing and return 0.

```c
size_t deinterleave(const int16_t *in, size_t frames, size_t channels, size_t ch, int16_t *out);
```

## Constraints
- Walk `in` with a pointer that advances by `channels` each step (a *stride*).
- No heap, O(1) extra memory.

**Expected complexity:** O(frames).

<details><summary>Hint 1</summary>

The first sample of channel `ch` is at `in + ch`.
</details>
<details><summary>Hint 2</summary>

`src += channels` moves to the same channel in the next frame.
</details>
<details><summary>Hint 3</summary>

Don't form a pointer past `in + frames * channels` (one past the end is fine). Advancing `src`
after the *last* copy can overshoot by up to `channels - 1` elements, which is technically
undefined. Count iterations with an index instead, or only advance when another copy follows.
</details>
