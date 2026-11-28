# 02 · Warm-up · Predict the type of an expression

**Type:** predict the output · **Time:** 10 min

The test prints the type of each expression using `_Generic`. Write the type name for each
line in [`answer.txt`](answer.txt), spelled as in the list below. Assume an LP64 Linux host
(`int` 32 bits, `long` 64 bits, `uint8_t` is `unsigned char`, `uint16_t` is `unsigned short`,
`uint32_t` is `unsigned int`, `int64_t` and `size_t`-sized types are `long`/`unsigned long`).

Type names: `int`, `unsigned int`, `long`, `unsigned long`, `long long`, `double`, `float`,
`unsigned char`, `unsigned short`.

```c
uint8_t u8 = 1; uint16_t u16 = 1; uint32_t u32 = 1; int32_t i32 = 1;
int64_t i64 = 1; float f = 1.0f; size_t n = 1;

/* 1 */ u8 + u8           /* 2 */ u16 * u16        /* 3 */ u32 + i32
/* 4 */ i64 + u32         /* 5 */ u8 + 1u          /* 6 */ n - 1
/* 7 */ f * 2             /* 8 */ f * 2.0          /* 9 */ -u8
/* 10 */ u8 << 1          /* 11 */ (uint8_t)(u8 << 1)  /* 12 */ 0x7FFFFFFF + 1u
/* 13 */ 2147483648       /* 14 */ u8 ? u16 : u32
```

```sh
ctest --preset debug -L exercise -R predict_expression_types --output-on-failure
```

<details><summary>Hint 1</summary>

Step 1, integer promotion: `unsigned char` and `unsigned short` become `int` (because `int` can
hold all their values). Step 2, the usual arithmetic conversions pick a common type for the two
operands.
</details>
<details><summary>Hint 2</summary>

If one operand is floating-point, the other converts to that floating type. `2` is an `int`
constant and `2.0` is a `double` constant.
</details>
<details><summary>Hint 3</summary>

Signed and unsigned of the same rank: the result is unsigned. Different ranks: if the signed
type can represent every value of the unsigned type, the result is the signed type. A decimal
constant without a suffix takes the first of `int`, `long`, `long long` that fits. A shift has
the type of its promoted *left* operand.
</details>
