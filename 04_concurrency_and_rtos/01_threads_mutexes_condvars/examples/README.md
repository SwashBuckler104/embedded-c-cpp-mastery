# Examples: threads, mutexes and condition variables

Each file is one small program. Read the code first, guess what it will print, then build
and run it from this folder.

| File | What it shows |
|---|---|
| [condvar_handoff.c](condvar_handoff.c) | One thread waits until another says "the data is ready" |
| [thread_basics.c](thread_basics.c) | Start threads, give each one its own work, collect results with join |
| [std_thread_basics.cpp](std_thread_basics.cpp) | The same tools in C++: threads, RAII locks, condition variables |

## Build and run

```sh
gcc -std=c17 -Wall -Wextra -g condvar_handoff.c -o condvar_handoff && ./condvar_handoff
gcc -std=c17 -Wall -Wextra -g thread_basics.c -o thread_basics && ./thread_basics
g++ -std=c++20 -Wall -Wextra -g std_thread_basics.cpp -o std_thread_basics && ./std_thread_basics
```

## Deliberate bugs

The `demo_ub_*` files contain a bug on purpose. Build them with the sanitizer flags shown
and read the report the program stops with. They are C++ because ThreadSanitizer does not
work with C11 `<threads.h>` on GCC 11 and Clang 14.

| File | The bug |
|---|---|
| [demo_ub_data_race.cpp](demo_ub_data_race.cpp) | Two threads increment a plain int |
| [demo_ub_lock_order_inversion.cpp](demo_ub_lock_order_inversion.cpp) | Two threads take two locks in opposite order |

```sh
g++ -std=c++20 -Wall -Wextra -g -O0 -fsanitize=thread demo_ub_data_race.cpp -o demo_ub_data_race && setarch -R ./demo_ub_data_race
g++ -std=c++20 -Wall -Wextra -g -O0 -fsanitize=thread demo_ub_lock_order_inversion.cpp -o demo_ub_lock_order_inversion && setarch -R ./demo_ub_lock_order_inversion
```

Each file ends with an "Expected output" comment: what it prints on a 64-bit Linux PC. On a
32-bit microcontroller (Cortex-M), pointers and `long` are 4 bytes, so sizes can differ.
