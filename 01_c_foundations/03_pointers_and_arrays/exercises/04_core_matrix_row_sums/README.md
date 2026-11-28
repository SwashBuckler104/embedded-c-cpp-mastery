# 04 · Core · Row and column sums with a pointer to an array

**Type:** implement · **Time:** 20 min

A 4-channel ADC fills a `int16_t samples[rows][4]` block, one row per scan. Implement both
functions. The parameter type `const int16_t (*m)[ADC_CHANNELS]` is a *pointer to a row of
4 samples*, which is what a 2D array decays to.

```c
#define ADC_CHANNELS 4
/* out[r] = sum of row r, for r in [0, rows) */
void row_sums(const int16_t (*m)[ADC_CHANNELS], size_t rows, int32_t *out);
/* out[c] = sum of column c over all rows, for c in [0, ADC_CHANNELS) */
void col_sums(const int16_t (*m)[ADC_CHANNELS], size_t rows, int32_t out[ADC_CHANNELS]);
```

## Constraints
- `rows` may be 0. `col_sums` must then write zeros.
- Accumulate in `int32_t` (16-bit sums overflow quickly).
- Don't flatten with casts. Use `m[r][c]` or `(*(m + r))[c]`.

**Expected complexity:** O(rows × channels).

<details><summary>Hint 1</summary>

`m + 1` advances by `sizeof(int16_t[4])` = 8 bytes: one whole row.
</details>
<details><summary>Hint 2</summary>

`m[r][c]` means `(*(m + r))[c]`. `*(m + r)` is a row (an array), which decays to `int16_t *`.
</details>
<details><summary>Hint 3</summary>

In `col_sums`, clear `out` first, then loop rows on the outside and columns on the inside.
That walks memory sequentially, which is cache-friendly.
</details>

## Follow-ups
- Why can't this function take `int16_t **m`?
- How would you write it for a run-time number of channels? (Flat `const int16_t *` plus a
  stride, `m[r * stride + c]`. MISRA discourages variable-length arrays.)
