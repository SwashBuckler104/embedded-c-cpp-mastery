# Examples: function pointers, callbacks and dispatch tables

Each file is one small program. Read the code first, guess what it will print, then build
and run it from this folder.

| File | What it shows |
|---|---|
| [callbacks_with_context.c](callbacks_with_context.c) | A callback gets its state through a void * context |
| [dispatch_table.c](dispatch_table.c) | A const table of {name, handler} instead of a long if/else |
| [fn_pointer_basics.c](fn_pointer_basics.c) | A function pointer holds the address of code |

## Build and run

```sh
gcc -std=c17 -Wall -Wextra -g callbacks_with_context.c -o callbacks_with_context && ./callbacks_with_context
gcc -std=c17 -Wall -Wextra -g dispatch_table.c -o dispatch_table && ./dispatch_table
gcc -std=c17 -Wall -Wextra -g fn_pointer_basics.c -o fn_pointer_basics && ./fn_pointer_basics
```

Each file ends with an "Expected output" comment: what it prints on a 64-bit Linux PC. On a
32-bit microcontroller (Cortex-M), pointers and `long` are 4 bytes, so sizes can differ.
