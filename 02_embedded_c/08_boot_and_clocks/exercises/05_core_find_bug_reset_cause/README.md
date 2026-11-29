# 05 · Core · Find the bug: every reset is "the reset button"

**Type:** find the bug · **Time:** 15-20 min

Field units log why they rebooted, so watchdog resets (a firmware hang) can be told apart from
brown-outs (a power problem). The log is useless: almost every entry says "reset pin", and on the
units that have reported a watchdog reset once, every later entry says "watchdog".

The cause comes from a reset-status register. On this part (modelled on the STM32F4 `RCC_CSR`):

| Bit | Flag | Set by |
|---|---|---|
| 31 | `LPWR` | low-power management reset |
| 30 | `WWDG` | window watchdog |
| 29 | `IWDG` | independent watchdog |
| 28 | `SFT` | software reset (`NVIC_SystemReset`) |
| 27 | `POR` | power-on (also sets `BOR` and `PIN`) |
| 26 | `PIN` | the NRST pin, **which every internal reset also drives**, so `PIN` is set alongside the real cause |
| 25 | `BOR` | brown-out (also sets `PIN`) |
| 24 | `RMVF` | write 1 to clear all the flags above; reads as 0 |

The flags are sticky: they survive later resets until software clears them.

```c
typedef enum { RST_UNKNOWN, RST_LOW_POWER, RST_WWDG, RST_IWDG, RST_SOFTWARE,
               RST_POWER_ON, RST_BROWNOUT, RST_PIN } reset_cause_t;

/* Read the register once at boot, decide the cause, and clear the flags.
 * Register access goes through csr_read() and csr_write(), provided by the test. */
reset_cause_t reset_cause_get(void);
```

There are two bugs in [`exercise.c`](exercise.c). Fix both.

```sh
ctest --preset debug -L exercise -R find_bug_reset_cause --output-on-failure
```

<details><summary>Hint 1</summary>

Which flag is set after *every* kind of reset? What happens if it's tested first?
</details>
<details><summary>Hint 2</summary>

Test the most specific causes first: `LPWR`, `WWDG`, `IWDG`, `SFT`, then `POR` (which also sets
`BOR`), then `BOR`, and `PIN` only when nothing else is set.
</details>
<details><summary>Hint 3</summary>

If nothing writes `RMVF`, a watchdog flag from last week is still there today.
</details>
