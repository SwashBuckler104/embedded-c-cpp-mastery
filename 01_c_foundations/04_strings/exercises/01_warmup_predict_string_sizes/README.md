# 01 · Warm-up · Predict the output: strings, sizes and lengths

**Type:** predict the output · **Time:** 5-10 min

LP64 Linux host (pointers are 8 bytes). Write each printed number in
[`answer.txt`](answer.txt), one per line.

```c
char a[] = "CAN";
const char *p = "CAN";
char b[10] = "CAN";
char c[3] = "CAN";
const char d[] = "ab\0cd";
const char e[] = "x" "yz";
char buf[6];

printf("%zu\n", sizeof a);                               /* 1 */
printf("%zu\n", sizeof p);                               /* 2 */
printf("%zu\n", strlen(p));                              /* 3 */
printf("%zu\n", sizeof b);                               /* 4 */
printf("%zu\n", strlen(b));                              /* 5 */
printf("%zu\n", sizeof c);                               /* 6 */
printf("%zu\n", sizeof d);                               /* 7 */
printf("%zu\n", strlen(d));                              /* 8 */
printf("%zu\n", sizeof e);                               /* 9 */
printf("%d\n", snprintf(buf, sizeof buf, "%d", 1234567));  /* 10 */
printf("%zu\n", strlen(buf));                            /* 11 */
printf("%zu\n", sizeof "\n");                            /* 12 */
```

```sh
ctest --preset debug -L exercise -R predict_string_sizes --output-on-failure
```

<details><summary>Hint 1</summary>

`sizeof` counts the whole array, including the terminator and any unused space. `strlen` counts
characters before the first `'\0'`.
</details>
<details><summary>Hint 2</summary>

`char c[3] = "CAN"` is legal C: the array is exactly 3 bytes, and there is **no** terminator.
Adjacent literals are joined by the compiler before anything else happens.
</details>
<details><summary>Hint 3</summary>

`snprintf` returns the length the output *would* have had. With a 6-byte buffer, it stores at
most 5 characters plus `'\0'`.
</details>
