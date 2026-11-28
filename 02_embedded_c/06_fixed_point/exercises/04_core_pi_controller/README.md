# 04 · Core · A fixed-point PI controller with anti-windup

**Type:** implement · **Time:** 30-40 min

A brushed-motor speed loop on an MCU without an FPU, in Q16.16. Every control step (the sample
time is folded into `ki`):

```
 e     = setpoint - measured
 integ = clamp(integ + ki * e, out_min, out_max)        <- anti-windup: the integrator can't run away
 out   = clamp(kp * e + integ, out_min, out_max)
```

Without the integrator clamp, a long saturation (motor stalled, rate-limited setpoint) winds the
integrator up far beyond the actuator's range, and the loop then overshoots for a long time after
the error reverses. That's integrator windup, a classic field problem.

```c
typedef struct {
    int32_t kp, ki;           /* Q16.16 gains (ki already multiplied by the sample time) */
    int32_t out_min, out_max; /* Q16.16 actuator limits, e.g. -1.0 .. +1.0 duty */
    int32_t integ;            /* Q16.16 integrator state */
} pi_q16_t;

void    pi_init(pi_q16_t *c, int32_t kp, int32_t ki, int32_t out_min, int32_t out_max);
int32_t pi_step(pi_q16_t *c, int32_t setpoint, int32_t measured);   /* returns the output, Q16.16 */
void    pi_reset(pi_q16_t *c);                                       /* integ = 0 */
```

## Constraints
- All arithmetic in fixed point with 64-bit intermediates: `e` may be large (it's a difference of
  two Q16.16 values), so compute it in 64 bits and saturate.
- Products round to nearest (as in exercise 03).

<details><summary>Hint 1</summary>

Write `static int32_t mul_q16(int32_t a, int32_t b)` and `static int32_t clamp(int64_t v, int32_t lo,
int32_t hi)` first.
</details>
<details><summary>Hint 2</summary>

`int64_t e = (int64_t)setpoint - measured;` and saturate it to the `int32_t` range before multiplying.
</details>
<details><summary>Hint 3</summary>

Clamp the integrator *after* adding `ki * e`, and before computing the output.
</details>
