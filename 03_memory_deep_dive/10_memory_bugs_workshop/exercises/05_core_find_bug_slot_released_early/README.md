# 05 · Core · Find the bug: the command that changes while you read it

**Type:** find the bug · **Time:** 15-20 min

A command queue between a UART interrupt and the main loop stores messages in a pool of four
slots (no heap). Under load, the main loop occasionally executes a command whose bytes are half
from one message and half from the next.

```c
#define MQ_SLOTS 4
typedef struct { uint8_t len; uint8_t data[15]; } msg_t;

void mq_init(void);
bool mq_send(const uint8_t *data, uint8_t len); /* producer: false if full or len > 15 */
const msg_t *mq_peek(void);                     /* consumer: the oldest message, or NULL;
                                                   valid until mq_release() */
void mq_release(void);                          /* consumer: done with the oldest message */
```

The consumer's pattern is `peek`, process (during which the interrupt may `send` more), then
`release`. Find the bug in [`exercise.c`](exercise.c).

```sh
ctest --preset debug -L exercise -R slot_released_early --output-on-failure
```

<details><summary>Hint 1</summary>

When does the slot of the message returned by `mq_peek` go back to the free pool?
</details>
<details><summary>Hint 2</summary>

A pool slot is reused as soon as it's free, just like heap memory. Returning it before the
consumer has finished is a use after free, without any `malloc`. Free the slot in `mq_release`.
(Sharing the queue with a real interrupt also needs the index updates to be atomic or done with
interrupts masked: see module 04.)
</details>
