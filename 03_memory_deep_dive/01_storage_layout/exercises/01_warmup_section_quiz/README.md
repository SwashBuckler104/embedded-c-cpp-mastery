# 01 · Warm-up · Quiz: which section?

**Type:** quiz · **Time:** 5-10 min

For a Cortex-M firmware image built with GCC, name where each object or piece of code ends
up: `text`, `rodata`, `data`, `bss`, `stack`, `heap`, or `none` (it occupies no memory of its
own). Answer `<n> <section>` per line in [`answer.txt`](answer.txt).

```c
const uint8_t kGamma[256] = {...};          /* 1 */
uint32_t g_baud = 115200;                   /* 2 */
static uint8_t s_dma_buf[1024];             /* 3 */
uint32_t g_errors = 0;                      /* 4  (explicitly zero) */
void uart_isr(void) { ... }                 /* 5  (the function's code) */
const char *g_name = "imu";                 /* 6  (the pointer g_name itself) */
/* 7: the characters of "imu" from line 6 */
int f(int x) {
    int y = x * 2;                          /* 8 */
    static int calls;                       /* 9 */
    uint8_t *p = malloc(16);                /* 10 (the 16 bytes p points to) */
    enum { kMax = 10 };                     /* 11 (kMax) */
    ...
}
```

<details><summary>Hint 1</summary>

`const` objects with static storage go to `.rodata`. But a *pointer to const* is not itself
const.
</details>
<details><summary>Hint 2</summary>

Zero-initialised statics (explicitly `= 0` or no initialiser) go to `.bss`, because storing
zeros in flash would waste space.
</details>
<details><summary>Hint 3</summary>

Enumeration constants are compile-time values, like `#define`. They have no address.
</details>
