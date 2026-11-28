# 04 · Core · More ADC resolution by oversampling, and supply-independent volts

**Type:** implement · **Time:** 25 min

Two standard ADC techniques for a 12-bit converter on a battery-powered board:

1. **Oversampling and decimation.** Summing `4^k` samples and shifting right by `k` gives `k` extra
   bits of resolution (if the signal carries a little noise, at least 1 LSB, which dithers it).
   16 samples give a 14-bit result, and 256 samples a 16-bit one.
2. **VREFINT calibration.** The ADC measures relative to `VDDA`, which drifts with the battery. The
   MCU stores the reading of its internal reference taken at the factory with `VDDA = 3000 mV`
   (`VREFINT_CAL`). Measuring the reference now gives `VDDA = 3000 * VREFINT_CAL / VREFINT_raw`.

```c
/* Sum 4^extra_bits samples and shift right by extra_bits: a (12 + extra_bits)-bit result.
 * extra_bits is 0..4 (up to 256 samples). */
uint32_t adc_oversample(const uint16_t *samples, unsigned extra_bits);

uint32_t adc_vdda_mv(uint16_t vrefint_raw, uint16_t vrefint_cal);          /* rounded */
uint32_t adc_to_mv(uint32_t raw, unsigned bits, uint32_t vdda_mv);         /* raw of a bits-wide result, rounded */
```

**Expected complexity:** O(4^extra_bits) and O(1).

<details><summary>Hint 1</summary>

`4^k` samples is `1u << (2 * k)`. Sum into a `uint32_t`: 256 x 4095 fits easily.
</details>
<details><summary>Hint 2</summary>

Full scale of a `bits`-wide result is `(1 << bits) - 1`, not `1 << bits`.
</details>
<details><summary>Hint 3</summary>

Round with half the divisor: `(vdda * raw + full / 2) / full`, computed in 64 bits (a 16-bit raw
times 3600 mV is fine in 32 bits, but be general).
</details>
