# 05 · Core · Find the bug: the callback whose context died

**Type:** find the bug · **Time:** 15-20 min

A sensor module registers a "data ready" callback with the SPI driver at start-up. The driver
stores the callback and its `void *ctx`, and calls it later, every time a transfer completes:

```c
void spi_register_done_callback(spi_driver_t *spi, spi_done_fn fn, void *ctx);
void spi_transfer_complete(spi_driver_t *spi, const uint8_t *rx, size_t len); /* "ISR" */

void sensor_start(spi_driver_t *spi, sensor_t *s);   /* registers the callback */
```

The first transfer after start-up works on the bench. In the full system, the converted
readings are garbage, and they change when unrelated code is added. Under ASan the test fails
with `stack-use-after-return`. Find the bug in [`exercise.c`](exercise.c) and fix it.

Run: `ctest --preset asan-ubsan -L exercise -R dangling_callback --output-on-failure`

<details><summary>Hint 1</summary>

What is the lifetime of the object whose address is passed as `ctx`?
</details>
<details><summary>Hint 2</summary>

`sensor_start` builds a `scaling_t` in a local variable and registers *its* address. When
`sensor_start` returns, that stack frame is gone, but the driver still holds the pointer.
</details>
<details><summary>Hint 3</summary>

The context must live at least as long as the registration. Store the scaling inside the
long-lived `sensor_t` (which the caller owns), and register the address of that. Rule:
**never register the address of a local as a callback context.**
</details>
