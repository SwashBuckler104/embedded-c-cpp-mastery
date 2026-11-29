# 01 · Warm-up · Hyperperiod, utilisation and the Liu & Layland test

**Type:** implement · **Time:** 15 min

Three numbers you compute before anything else when sizing a periodic task set:

- the **hyperperiod**, the least common multiple of the periods: the schedule repeats after it,
  so a simulation over one hyperperiod from the critical instant covers every case
- the **utilisation** `U = Σ Cᵢ/Tᵢ`: above 1, no scheduler can keep up
- the **Liu & Layland bound** `n(2^(1/n) − 1)`: below it, rate-monotonic priorities always meet
  implicit deadlines

```c
typedef struct { uint32_t c, t; } periodic_t;
uint64_t hyperperiod(const periodic_t *tasks, size_t n);   /* 0 on overflow or bad input */
uint32_t utilisation_ppm(const periodic_t *tasks, size_t n);
bool ll_test(const periodic_t *tasks, size_t n);
```

Integer arithmetic only (the bounds are tabulated in ppm). Round each task's utilisation **up**,
so the total never under-estimates. Implement them in [`exercise.c`](exercise.c).

```sh
ctest --preset debug -L exercise -R hyperperiod_utilisation --output-on-failure
```

<details><summary>Hint 1</summary>

`lcm(a, b) = a / gcd(a, b) * b`. Divide before multiplying, and check `q > UINT64_MAX / b`
before the multiply.
</details>
<details><summary>Hint 2</summary>

Rounding up: `(c * 1000000 + t - 1) / t`, computed in 64 bits.
</details>
<details><summary>Why the hyperperiod matters in practice</summary>

Choosing periods that divide each other (1, 2, 4, 20 ms rather than 1, 3, 7, 19 ms) keeps the
hyperperiod short, which makes analysis, simulation and testing tractable. Periods that are
pairwise coprime can make it longer than any test will ever run.
</details>
