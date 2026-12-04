# Examples: alignment and padding

Each file is one small program. Read the code first, guess what it will print, then build
and run it from this folder.

| File | What it shows |
|---|---|
| [padding_probe.c](padding_probe.c) | Natural alignment and the padding it forces |
| [unaligned_access.c](unaligned_access.c) | Reading a multi-byte value from any byte offset, portably |

## Build and run

```sh
gcc -std=c17 -Wall -Wextra -g padding_probe.c -o padding_probe && ./padding_probe
gcc -std=c17 -Wall -Wextra -g unaligned_access.c -o unaligned_access && ./unaligned_access
```

## Deliberate bugs

The `demo_ub_*` files contain a bug on purpose. Build them with the sanitizer flags shown
and read the report the program stops with.

| File | The bug |
|---|---|
| [demo_ub_misaligned_load.c](demo_ub_misaligned_load.c) | A misaligned uint32_t load |

```sh
gcc -std=c17 -Wall -Wextra -g -O0 -fsanitize=address,undefined demo_ub_misaligned_load.c -o demo_ub_misaligned_load && ./demo_ub_misaligned_load
```

Each file ends with an "Expected output" comment: what it prints on a 64-bit Linux PC. On a
32-bit microcontroller (Cortex-M), pointers and `long` are 4 bytes, so sizes can differ.
