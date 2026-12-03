# Examples: undefined behaviour

Each file is one small program. Read the code first, guess what it will print, then build
and run it from this folder.

| File | What it shows |
|---|---|
| [checked_arithmetic.c](checked_arithmetic.c) | Handling overflow without undefined behaviour |

## Build and run

```sh
gcc -std=c17 -Wall -Wextra -g checked_arithmetic.c -o checked_arithmetic && ./checked_arithmetic
```

## Deliberate bugs

The `demo_ub_*` files contain a bug on purpose. Build them with the sanitizer flags shown
and read the report the program stops with. No sanitizer catches
`demo_ub_strict_aliasing.c`, `demo_ub_uninitialised.c`, `demo_ub_unsequenced.c`: their
comment says what does.

| File | The bug |
|---|---|
| [demo_ub_null_deref.c](demo_ub_null_deref.c) | Dereferencing NULL |
| [demo_ub_out_of_bounds.c](demo_ub_out_of_bounds.c) | Writing past an array |
| [demo_ub_shift_too_far.c](demo_ub_shift_too_far.c) | Shifting too far |
| [demo_ub_signed_overflow.c](demo_ub_signed_overflow.c) | Signed integer overflow |
| [demo_ub_strict_aliasing.c](demo_ub_strict_aliasing.c) | Breaking strict aliasing |
| [demo_ub_uninitialised.c](demo_ub_uninitialised.c) | Reading an uninitialised local |
| [demo_ub_unsequenced.c](demo_ub_unsequenced.c) | Unsequenced modifications |
| [demo_ub_use_after_free.c](demo_ub_use_after_free.c) | Use after free |

```sh
gcc -std=c17 -Wall -Wextra -g -O0 -fsanitize=address,undefined demo_ub_null_deref.c -o demo_ub_null_deref && ./demo_ub_null_deref
gcc -std=c17 -Wall -Wextra -g -O0 -fsanitize=address,undefined demo_ub_out_of_bounds.c -o demo_ub_out_of_bounds && ./demo_ub_out_of_bounds
gcc -std=c17 -Wall -Wextra -g -O0 -fsanitize=address,undefined demo_ub_shift_too_far.c -o demo_ub_shift_too_far && ./demo_ub_shift_too_far
gcc -std=c17 -Wall -Wextra -g -O0 -fsanitize=address,undefined demo_ub_signed_overflow.c -o demo_ub_signed_overflow && ./demo_ub_signed_overflow
gcc -std=c17 -Wall -Wextra -g -O0 demo_ub_strict_aliasing.c -o demo_ub_strict_aliasing && ./demo_ub_strict_aliasing
gcc -std=c17 -Wall -Wextra -g -O0 demo_ub_uninitialised.c -o demo_ub_uninitialised && ./demo_ub_uninitialised
gcc -std=c17 -Wall -Wextra -g -O0 demo_ub_unsequenced.c -o demo_ub_unsequenced && ./demo_ub_unsequenced
gcc -std=c17 -Wall -Wextra -g -O0 -fsanitize=address,undefined demo_ub_use_after_free.c -o demo_ub_use_after_free && ./demo_ub_use_after_free
```

Each file ends with an "Expected output" comment: what it prints on a 64-bit Linux PC. On a
32-bit microcontroller (Cortex-M), pointers and `long` are 4 bytes, so sizes can differ.
