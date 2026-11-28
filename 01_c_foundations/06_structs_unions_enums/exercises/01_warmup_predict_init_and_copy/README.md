# 01 · Warm-up · Predict the output: initialisation and copying

**Type:** predict the output · **Time:** 10 min

Write each printed line in [`answer.txt`](answer.txt).

```c
typedef struct { uint8_t id; uint8_t buf[3]; char *tag; int gains[2]; } cfg_t;

char text[] = "abc";
cfg_t a = {.id = 5, .buf = {1, [2] = 9}, .tag = text};
cfg_t b = a;
b.buf[0] = 42;
b.gains[1] = 7;
b.tag[0] = 'X';
cfg_t c = {0};
cfg_t d = {.gains[1] = 3, .id = 2};

printf("%d %d %d\n", a.buf[0], a.buf[1], a.buf[2]);   /* 1 */
printf("%d %d\n", b.buf[0], a.gains[1]);              /* 2 */
printf("%s %s\n", a.tag, b.tag);                      /* 3 */
printf("%d %d\n", c.id, c.tag == NULL);               /* 4 */
printf("%d %d %d\n", d.id, d.gains[0], d.gains[1]);   /* 5 */
printf("%d\n", a.tag == b.tag);                       /* 6 */
```

```sh
ctest --preset debug -L exercise -R predict_init_and_copy --output-on-failure
```

<details><summary>Hint 1</summary>

Any member or element you don't name in an initialiser is zero-initialised (NULL for
pointers), as if it were a static object.
</details>
<details><summary>Hint 2</summary>

`b = a` copies every member. Arrays *inside* a struct are copied element by element. A
pointer member is copied as an address, so both structs point at the same `text`.
</details>
<details><summary>Hint 3</summary>

`.buf = {1, [2] = 9}` sets element 0 to 1 and element 2 to 9, and leaves element 1 zero.
</details>
