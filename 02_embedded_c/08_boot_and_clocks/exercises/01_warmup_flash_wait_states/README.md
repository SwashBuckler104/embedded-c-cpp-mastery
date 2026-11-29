# 01 · Warm-up · Flash wait states, and the order of a clock change

**Type:** implement · **Time:** 15 min

Flash is slower than a fast core. Above a certain clock the CPU must wait extra cycles on every
flash access, set in the flash latency register. How many depends on the clock and on the supply
voltage. This exercise's part (modelled on the STM32F4) allows at most 168 MHz and needs:

| Supply range | One more wait state for every | 168 MHz needs |
|---|---|---|
| `VDD_2V7_3V6` | 30 MHz | 5 wait states |
| `VDD_2V4_2V7` | 24 MHz | 6 wait states |

So at 2.7-3.6 V: 0 wait states up to 30 MHz, 1 above 30 and up to 60 MHz, and so on.

Changing the clock also has an order. Raise the wait states **before** speeding up (or the
flash is read too fast and the core fetches garbage), and lower them only **after** slowing down.
Read the latency register back after writing it, because the write takes effect a few cycles
later.

```c
typedef enum { VDD_2V7_3V6, VDD_2V4_2V7 } vdd_range_t;

/* Wait states needed for hclk_hz, or -1 if hclk_hz is 0 or above 168 MHz. */
int flash_wait_states(uint32_t hclk_hz, vdd_range_t range);

typedef enum { STEP_SET_LATENCY, STEP_VERIFY_LATENCY, STEP_SWITCH_CLOCK } step_kind_t;
typedef struct { step_kind_t kind; uint32_t value; } step_t; /* value: wait states, or clock Hz */

/* Write the steps to go from old_hz to new_hz into out[3]; return how many (0 on bad input).
 * If the wait states don't change, only STEP_SWITCH_CLOCK is needed. Otherwise the plan is
 * SET_LATENCY + VERIFY_LATENCY (both with the new wait states) and SWITCH_CLOCK, in the safe order. */
size_t clock_change_plan(uint32_t old_hz, uint32_t new_hz, vdd_range_t range, step_t out[3]);
```

```sh
ctest --preset debug -L exercise -R flash_wait_states --output-on-failure
```

<details><summary>Hint 1</summary>

For a step of `S` Hz, the wait states are `(hclk - 1) / S`: 30 MHz gives 0, 30 000 001 Hz gives 1.
</details>
<details><summary>Hint 2</summary>

Speeding up: latency first, then the clock. Slowing down: the clock first, then the latency.
</details>
