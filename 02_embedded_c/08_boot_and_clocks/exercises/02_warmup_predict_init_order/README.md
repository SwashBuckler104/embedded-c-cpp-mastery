# 02 · Warm-up · Predict the output: what runs before and after `main`

**Type:** predict the output · **Time:** 10 min

GCC and Clang let C code run functions before `main` (constructors, from `.init_array`) and after
it (destructors, from `.fini_array`). On a microcontroller the startup code runs the
constructors, and the destructors usually never run, because `main` never returns. On a hosted
system (Linux, glibc), what does this program print? Write each line in
[`answer.txt`](answer.txt).

```c
static int g_value = 5;

__attribute__((constructor(200))) static void late(void)  { printf("late %d\n", g_value); g_value += 1; }
__attribute__((constructor(101))) static void early(void) { printf("early %d\n", g_value); g_value *= 2; }
__attribute__((constructor))      static void plain(void) { printf("plain %d\n", g_value); }
__attribute__((destructor(101)))  static void d101(void)  { printf("d101\n"); }
__attribute__((destructor(200)))  static void d200(void)  { printf("d200\n"); }

static void bye1(void) { printf("bye1\n"); }
static void bye2(void) { printf("bye2\n"); }

int main(void) {
    printf("main %d\n", g_value);
    atexit(bye1);
    atexit(bye2);
    return 0;
}
```

```sh
ctest --preset debug -L exercise -R predict_init_order --output-on-failure
```

<details><summary>Hint 1</summary>

`g_value` is in `.data`, so it holds 5 before any code runs. Constructors with a priority run in
increasing priority order, and constructors without one run after all of those.
</details>
<details><summary>Hint 2</summary>

`exit` (which returning from `main` calls) runs `atexit` handlers in reverse order of
registration. Destructors run after those here, in the reverse of constructor order: the highest
priority number first.
</details>
