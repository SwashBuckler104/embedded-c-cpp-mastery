# Examples: `malloc` and `free` internals

Each file is one small program. Read the code first, guess what it will print, then build
and run it from this folder.

| File | What it shows |
|---|---|
| [external_fragmentation.c](external_fragmentation.c) | free memory you can't use: external fragmentation |
| [glibc_malloc_probe.c](glibc_malloc_probe.c) | What a general-purpose malloc really gives you for a request |

## Build and run

```sh
gcc -std=c17 -Wall -Wextra -g external_fragmentation.c -o external_fragmentation && ./external_fragmentation
gcc -std=c17 -Wall -Wextra -g glibc_malloc_probe.c -o glibc_malloc_probe && ./glibc_malloc_probe
```

Files that end with an "Expected output" comment show what they print on a 64-bit Linux PC.
`glibc_malloc_probe.c` has none, because the output changes between compilers or between
runs. On a 32-bit microcontroller (Cortex-M), pointers and `long` are 4 bytes, so sizes can
differ.
