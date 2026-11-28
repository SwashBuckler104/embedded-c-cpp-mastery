# 02 · Warm-up · Predict the output: sizeof

**Type:** predict the output · **Time:** 5 min

Assume an LP64 host (x86-64 or AArch64 Linux: `int` is 4 bytes, pointers are 8). Write what
each `printf` prints, one number per line, in [`answer.txt`](answer.txt). Then run the test:
it runs this exact code and compares the result with your answers.

```c
static size_t param_size(const uint32_t regs[8]) { return sizeof regs; }

uint32_t regs[8] = {0};
uint32_t *p = regs;
char name[] = "SPI1";
const char *label = "SPI1";
uint16_t grid[3][5] = {{0}};

printf("%zu\n", sizeof regs);       /* 1 */
printf("%zu\n", sizeof p);          /* 2 */
printf("%zu\n", sizeof *p);         /* 3 */
printf("%zu\n", sizeof name);       /* 4 */
printf("%zu\n", sizeof label);      /* 5 */
printf("%zu\n", strlen(label));     /* 6 */
printf("%zu\n", sizeof grid);       /* 7 */
printf("%zu\n", sizeof grid[0]);    /* 8 */
printf("%zu\n", sizeof &regs);      /* 9 */
printf("%zu\n", param_size(regs));  /* 10 */
```

```sh
ctest --preset debug -L exercise -R predict_sizeof --output-on-failure
```

<details><summary>Hint 1</summary>

Only three things stop an array decaying: `sizeof`, unary `&`, and a string literal used to
initialise a char array.
</details>
<details><summary>Hint 2</summary>

`&regs` is a pointer (to an array), so its size is a pointer's size.
</details>
<details><summary>Hint 3</summary>

A parameter declared as `uint32_t regs[8]` has type `const uint32_t *`. Line 10 is the same as
line 2.
</details>
