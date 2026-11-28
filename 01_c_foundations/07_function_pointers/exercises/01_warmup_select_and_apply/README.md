# 01 · Warm-up · Pass, return and store function pointers

**Type:** implement · **Time:** 10 min

Syntax fluency: take a function pointer as a parameter, return one, and keep a table of them.

```c
typedef int32_t (*unary_fn)(int32_t);

int32_t negate(int32_t x);       /* -x; INT32_MIN maps to INT32_MAX (saturate) */
int32_t twice(int32_t x);        /* 2x, saturating at INT32_MIN/INT32_MAX */

void     apply_in_place(int32_t *v, size_t n, unary_fn f);   /* v[i] = f(v[i]) */
unary_fn op_by_name(const char *name);                       /* "neg" or "twice", else NULL */
int32_t  compose(unary_fn f, unary_fn g, int32_t x);         /* f(g(x)); a NULL fn acts as identity */
```

## Constraints
- No undefined behaviour: saturate instead of overflowing.
- `apply_in_place` with `f == NULL` does nothing.

**Expected complexity:** O(n) for `apply_in_place`, O(1) otherwise.

<details><summary>Hint 1</summary>

The parameter type `unary_fn f` is a pointer, so call it as `f(v[i])`.
</details>
<details><summary>Hint 2</summary>

`op_by_name` returns a function's name, which decays to a pointer: `return negate;`.
</details>
<details><summary>Hint 3</summary>

`twice`: if `x > INT32_MAX / 2`, return `INT32_MAX`. If `x < INT32_MIN / 2`, return
`INT32_MIN`.
</details>
