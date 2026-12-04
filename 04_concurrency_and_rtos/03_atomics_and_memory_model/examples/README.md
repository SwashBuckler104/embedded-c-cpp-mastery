# Examples: atomics and the memory model

Each file is one small program. Read the code first, guess what it will print, then build
and run it from this folder.

| File | What it shows |
|---|---|
| [cas_and_lock_freedom.cpp](cas_and_lock_freedom.cpp) | compare-and-swap: the building block of lock-free code |
| [message_passing.c](message_passing.c) | Publish data with a release store, read it after an acquire load |
| [store_buffering_litmus.cpp](store_buffering_litmus.cpp) | The one test that seq_cst passes and release/acquire fails |

## Build and run

```sh
g++ -std=c++20 -Wall -Wextra -g -pthread cas_and_lock_freedom.cpp -o cas_and_lock_freedom && ./cas_and_lock_freedom
gcc -std=c17 -Wall -Wextra -g -pthread message_passing.c -o message_passing && ./message_passing
g++ -std=c++20 -Wall -Wextra -g -O2 -pthread store_buffering_litmus.cpp -o store_buffering_litmus && ./store_buffering_litmus
```

Files that end with an "Expected output" comment show what they print on a 64-bit Linux PC.
`store_buffering_litmus.cpp` has none, because the output changes between compilers or
between runs. On a 32-bit microcontroller (Cortex-M), pointers and `long` are 4 bytes, so
sizes can differ.
