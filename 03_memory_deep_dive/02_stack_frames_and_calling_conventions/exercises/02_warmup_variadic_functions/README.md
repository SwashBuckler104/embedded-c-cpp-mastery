# 02 · Warm-up · Variadic functions: `va_list`, promotions and `va_copy`

**Type:** implement · **Time:** 15-20 min

A variadic function receives no type information: the caller pushes or passes arguments
according to the calling convention after the **default argument promotions** (`char`, `short`
and `bool` become `int`; `float` becomes `double`), and the callee must ask `va_arg` for exactly
the promoted type. Asking for `float` or `char` is undefined behaviour.

```c
/* The largest of count ints (count >= 1). */
int max_of(int count, ...);

/* Sum of int arguments up to (not including) a terminating 0 sentinel. */
long sum_until_zero(int first, ...);

/* Mean of count values that callers pass as float or double. */
double mean_of(int count, ...);

/* Write both the minimum and maximum of count ints, walking the list twice with va_copy
 * (once per result) to practise it. count >= 1. */
void min_max(int *min, int *max, int count, ...);
```

```sh
ctest --preset debug -L exercise -R variadic_functions --output-on-failure
```

<details><summary>Hint 1</summary>

`va_start(ap, last_named)`, then `va_arg(ap, int)` or `va_arg(ap, double)`, then `va_end(ap)`.
</details>
<details><summary>Hint 2</summary>

`va_copy(ap2, ap)` before the first walk gives a second, independent cursor; each copy needs its
own `va_end`.
</details>
<details><summary>Hint 3</summary>

In `sum_until_zero`, `first` is a named parameter, so it isn't in the `va_list`: handle it before
the loop (and stop at once if it's already 0).
</details>
