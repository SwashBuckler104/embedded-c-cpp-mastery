# Examples: why embedded avoids the heap

Each file is one small program. Read the code first, guess what it will print, then build
and run it from this folder.

| File | What it shows |
|---|---|
| [arena_per_frame.c](arena_per_frame.c) | A bump arena for per-cycle scratch memory: no free, only reset |
| [init_then_freeze.c](init_then_freeze.c) | Allocate only during initialisation, then freeze the heap |
| [object_pool.cpp](object_pool.cpp) | A fixed-block object pool in C++: placement new, no heap |

## Build and run

```sh
gcc -std=c17 -Wall -Wextra -g arena_per_frame.c -o arena_per_frame && ./arena_per_frame
gcc -std=c17 -Wall -Wextra -g init_then_freeze.c -o init_then_freeze && ./init_then_freeze
g++ -std=c++20 -Wall -Wextra -g object_pool.cpp -o object_pool && ./object_pool
```

Each file ends with an "Expected output" comment: what it prints on a 64-bit Linux PC. On a
32-bit microcontroller (Cortex-M), pointers and `long` are 4 bytes, so sizes can differ.
