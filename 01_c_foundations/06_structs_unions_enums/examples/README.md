# Examples: structs, unions, enums and bit-fields

Each file is one small program. Read the code first, guess what it will print, then build
and run it from this folder.

| File | What it shows |
|---|---|
| [bitfields_and_flex_arrays.c](bitfields_and_flex_arrays.c) | bit-fields for packing flags, flexible arrays for payloads |
| [enums_as_indices.c](enums_as_indices.c) | Enums as table indices, kept in sync by the compiler |
| [struct_basics.c](struct_basics.c) | initialising, copying and passing structs |
| [tagged_union.c](tagged_union.c) | One of several message types in the same storage, with a tag |

## Build and run

```sh
gcc -std=c17 -Wall -Wextra -g bitfields_and_flex_arrays.c -o bitfields_and_flex_arrays && ./bitfields_and_flex_arrays
gcc -std=c17 -Wall -Wextra -g enums_as_indices.c -o enums_as_indices && ./enums_as_indices
gcc -std=c17 -Wall -Wextra -g struct_basics.c -o struct_basics && ./struct_basics
gcc -std=c17 -Wall -Wextra -g tagged_union.c -o tagged_union && ./tagged_union
```

Each file ends with an "Expected output" comment: what it prints on a 64-bit Linux PC. On a
32-bit microcontroller (Cortex-M), pointers and `long` are 4 bytes, so sizes can differ.
