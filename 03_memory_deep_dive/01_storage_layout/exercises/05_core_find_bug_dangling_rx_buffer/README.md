# 05 · Core · Find the bug: the receive buffer that lived on the stack

**Type:** find the bug · **Time:** 15 min

An asynchronous UART driver remembers the caller's buffer and fills it later, from the
receive-complete interrupt. The application asks for a 4-byte sensor reading and parses it
when the transfer is done. On the bench the value is usually right. In the field it's
occasionally garbage, and the device sometimes crashes after an unrelated function call.
Under `asan-ubsan`, ASan reports **`stack-use-after-return`**.

[`exercise.c`](exercise.c) contains the driver and the application. Fix the application
without changing the driver's contract ("the buffer must stay valid until completion") or
the API in [`api.h`](api.h):

```c
bool app_request_reading(void);                               /* start a 4-byte read */
void uart_rx_complete_isr(const uint8_t *incoming, size_t n); /* "hardware" completion */
bool app_poll_reading(uint16_t *out);                         /* true once data arrived */
```

<details><summary>Hint 1</summary>

Where does `buf` in `app_request_reading` live, and what happens to that memory when the
function returns?
</details>
<details><summary>Hint 2</summary>

The ISR writes into a stack frame that now belongs to whatever function runs next. That's the
"crash after an unrelated call".
</details>
<details><summary>Hint 3</summary>

The buffer must outlive the transfer: give it static storage duration, a file-scope
`static uint8_t s_rx[4];` owned by the application module.
</details>

## Why ASan needs an option for this
Detecting use-after-return requires ASan to move frames onto a "fake stack" that isn't
reused immediately. It's the default since Clang 15 and opt-in with GCC and older Clang.
This repo's test binaries opt in through `__asan_default_options()` in the harness, and CTest
also sets `ASAN_OPTIONS=detect_stack_use_after_return=1`.
