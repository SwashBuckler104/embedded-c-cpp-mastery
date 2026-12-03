# Examples: `static`, `extern`, linkage and translation units

Each file is one small program. Read the code first, guess what it will print, then build
and run it from this folder.

| File | What it shows |
|---|---|
| [module_private/](module_private/) | Using a module only through its header; static keeps its internals private |
| [static_locals.c](static_locals.c) | A static local variable keeps its value between calls |

## Build and run

```sh
cd module_private && gcc -std=c17 -Wall -Wextra -g main.c sensor.c -o module_private && ./module_private && cd ..
gcc -std=c17 -Wall -Wextra -g static_locals.c -o static_locals && ./static_locals
```

Each file ends with an "Expected output" comment: what it prints on a 64-bit Linux PC. On a
32-bit microcontroller (Cortex-M), pointers and `long` are 4 bytes, so sizes can differ.
