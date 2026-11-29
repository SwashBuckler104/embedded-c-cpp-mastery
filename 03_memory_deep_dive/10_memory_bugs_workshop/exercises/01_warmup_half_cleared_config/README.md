# 01 · Warm-up · Find the bug: the half-cleared configuration

**Type:** find the bug · **Time:** 10 min

After a configuration reset, a UART sometimes comes up with flow control enabled and a garbage
device name, depending on what was in RAM before.

```c
typedef struct {
    uint32_t baud;
    uint8_t parity, stop_bits, flow_control;
    char name[16];
    uint32_t timeout_ms;
} uart_cfg_t;

/* Zero every byte, then set the defaults: 115200 baud, 1 stop bit, 100 ms timeout. */
void uart_cfg_reset(uart_cfg_t *cfg);
```

The project zeroes memory with its own `mem_zero(void *p, size_t n)` helper. Find the bug in
[`exercise.c`](exercise.c).

```sh
ctest --preset debug -L exercise -R half_cleared_config --output-on-failure
```

<details><summary>Hint 1</summary>

How many bytes is `sizeof cfg`, when `cfg` is a `uart_cfg_t *`?
</details>
<details><summary>Hint 2</summary>

Write `sizeof *cfg`: it follows the pointer's type, so it stays right if the struct changes. GCC's
`-Wsizeof-pointer-memaccess` (in `-Wall`) catches this slip in direct `memset`/`memcpy` calls, but
not through a wrapper like `mem_zero`.
</details>
