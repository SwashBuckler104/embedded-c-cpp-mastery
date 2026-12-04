# Examples: the C++ angle

Each file is one small program. Read the code first, guess what it will print, then build
and run it from this folder.

| File | What it shows |
|---|---|
| [pmr_static_arena.cpp](pmr_static_arena.cpp) | std::pmr containers that take their memory from a static buffer |
| [raii_guards.cpp](raii_guards.cpp) | RAII guards: release a resource on every way out of a scope |
| [unique_ptr_deleters.cpp](unique_ptr_deleters.cpp) | std::unique_ptr with a custom deleter that returns objects to a pool |

## Build and run

```sh
g++ -std=c++20 -Wall -Wextra -g pmr_static_arena.cpp -o pmr_static_arena && ./pmr_static_arena
g++ -std=c++20 -Wall -Wextra -g raii_guards.cpp -o raii_guards && ./raii_guards
g++ -std=c++20 -Wall -Wextra -g unique_ptr_deleters.cpp -o unique_ptr_deleters && ./unique_ptr_deleters
```

Each file ends with an "Expected output" comment: what it prints on a 64-bit Linux PC. On a
32-bit microcontroller (Cortex-M), pointers and `long` are 4 bytes, so sizes can differ.
