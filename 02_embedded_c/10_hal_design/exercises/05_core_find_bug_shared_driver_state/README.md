# 05 · Core · Find the bug: the GNSS bytes that arrive at the radio

**Type:** find the bug · **Time:** 15 min

A UART driver was written for a board with one serial port. The next board has two: UART1 talks
to a GNSS receiver and UART2 to a telemetry radio. Each module registers a receive callback with
its own context. Now the GNSS parser receives nothing, the radio module receives NMEA sentences,
and the byte counters are wrong.

```c
typedef void (*uart_rx_cb_t)(void *ctx, uint8_t byte);

typedef struct {
    uint32_t base;      /* peripheral base address */
    uart_rx_cb_t rx_cb; /* per-instance state */
    void *rx_ctx;
    uint32_t rx_count;
} uart_t;

void uart_init(uart_t *u, uint32_t base);
void uart_set_rx_callback(uart_t *u, uart_rx_cb_t cb, void *ctx);
/* Called from that instance's interrupt vector with the byte read from its data register. */
void uart_rx_irq(uart_t *u, uint8_t byte);
uint32_t uart_rx_count(const uart_t *u);
```

Find the bug in [`exercise.c`](exercise.c) and fix it.

```sh
ctest --preset debug -L exercise -R find_bug_shared_driver_state --output-on-failure
```

<details><summary>Hint 1</summary>

Where does `uart_set_rx_callback` store the callback? How many copies of that storage exist,
however many UARTs there are?
</details>
<details><summary>Hint 2</summary>

File-scope `static` variables are one per program, not one per instance. Everything that differs
between instances belongs in the instance struct, which the caller allocates (and which the vector
stub for each UART passes in).
</details>
