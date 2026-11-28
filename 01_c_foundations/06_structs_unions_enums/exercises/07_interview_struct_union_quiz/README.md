# 07 · Interview · Quiz: structs, unions, enums and bit-fields

**Type:** quiz · **Time:** 10 min

True or false, for standard C17? Write one line per statement in [`answer.txt`](answer.txt),
formatted like `1 true`. The test stores hashes, so it won't reveal the answers.

| # | Statement |
|---|---|
| 1 | The order in which bit-fields are allocated within a storage unit is implementation-defined. |
| 2 | You can take the address of a bit-field member with `&`. |
| 3 | A bit-field declared as plain `int` (no `signed` or `unsigned`) may be signed or unsigned, depending on the implementation. |
| 4 | In C, enumeration constants have type `int`. |
| 5 | `sizeof` an enum type is always `sizeof(int)`. |
| 6 | The size of a union is always exactly the size of its largest member. |
| 7 | Assigning one struct to another copies arrays that are members of the struct. |
| 8 | Two structs of the same type can be compared with `==`. |
| 9 | In C, reading a union member other than the one most recently written is always undefined behaviour. |
| 10 | A flexible array member adds to the `sizeof` of its struct. |
| 11 | Members not named in a designated initialiser are zero-initialised. |
| 12 | Bit-fields are a portable way to describe a hardware register's layout. |

<details><summary>Hint 1</summary>

Most bit-field properties are implementation-defined: bit order, whether a field can straddle
units, the signedness of plain `int` fields, and which types besides `_Bool`, `signed int` and
`unsigned int` are allowed.
</details>
<details><summary>Hint 2</summary>

The enum *constants* and the enum *type* are different things in C. Toolchains such as
`arm-none-eabi-gcc` often use `-fshort-enums`.
</details>
<details><summary>Hint 3</summary>

C (unlike C++) explicitly allows reading another union member: the bytes are reinterpreted as
the new type. It's only a problem if those bytes aren't a valid value of that type. Unions
may have trailing padding so that an array of them keeps every member aligned.
</details>
