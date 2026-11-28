# 01 · Warm-up · Predict the output: Q-format values

**Type:** predict the output · **Time:** 10 min

Q15 is `int16_t` with 15 fraction bits (`value = raw / 32768`), Q8.8 is `int16_t` with 8, and
Q16.16 is `int32_t` with 16. Write each printed integer in [`answer.txt`](answer.txt).

```c
printf("%d\n", (int16_t)(0.25 * 32768));                 /* 1: Q15 of 0.25 */
printf("%d\n", (int16_t)(-2.5 * 256));                   /* 2: Q8.8 of -2.5 */
printf("%d\n", (int32_t)(0.001 * 65536));                /* 3: Q16.16 of 0.001 (the cast truncates) */
printf("%d\n", 24576 * 1000 / 32768);                    /* 4: Q15 raw 24576, in thousandths */
printf("%d\n", (16384 * 16384) >> 15);                   /* 5: Q15 0.5 * 0.5 */
printf("%d\n", 0x0180 * 1000 / 256);                     /* 6: Q8.8 raw 0x0180, in thousandths */
printf("%d\n", (int)(32767 * 1000000LL / 32768));        /* 7: largest Q15, in millionths */
printf("%d\n", (int)(((long long)65536 * 65536) >> 16)); /* 8: Q16.16 1.0 * 1.0 */
printf("%d\n", 384 + 16384);                             /* 9: Q8.8 1.5 + Q15 0.5, added raw (a bug) */
printf("%d\n", 16768 * 1000 / 256);                      /* 10: ...and line 9 read as Q8.8, in thousandths */
```

```sh
ctest --preset debug -L exercise -R predict_q_values --output-on-failure
```

<details><summary>Hint 1</summary>

Encoding: `raw = value * 2^f`. Decoding: `value = raw / 2^f`.
</details>
<details><summary>Hint 2</summary>

0.001 * 65536 = 65.536, and a cast to an integer type truncates toward zero.
</details>
<details><summary>Hint 3</summary>

Line 9 adds numbers in two different formats. The result means nothing in either, which is why
fixed-point code keeps the format in the type or the name (`speed_q8`, `gain_q15`).
</details>
