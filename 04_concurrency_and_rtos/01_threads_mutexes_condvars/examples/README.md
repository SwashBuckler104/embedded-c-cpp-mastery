# Examples: threads, mutexes and condition variables

Each file is one small program. Read the code first, guess what it will print, then build
and run it from this folder.

| File | What it shows |
|---|---|
| [condvar_handoff.c](condvar_handoff.c) | One thread waits until another says "the data is ready" |
| [pthread_basics.c](pthread_basics.c) | Start threads, give each one its own work, collect results with join |
| [std_thread_basics.cpp](std_thread_basics.cpp) | The same tools in C++: threads, RAII locks, condition variables |

## Build and run

```sh
gcc -std=c17 -Wall -Wextra -g -pthread condvar_handoff.c -o condvar_handoff && ./condvar_handoff
gcc -std=c17 -Wall -Wextra -g -pthread pthread_basics.c -o pthread_basics && ./pthread_basics
g++ -std=c++20 -Wall -Wextra -g -pthread std_thread_basics.cpp -o std_thread_basics && ./std_thread_basics
```

## Deliberate bugs

The `demo_ub_*` files contain a bug on purpose. Build them with the sanitizer flags shown
and read the report the program stops with.

| File | The bug |
|---|---|
| [demo_ub_data_race.c](demo_ub_data_race.c) | Two threads increment a plain int |
| [demo_ub_lock_order_inversion.c](demo_ub_lock_order_inversion.c) | Two threads take two locks in opposite order |

```sh
gcc -std=c17 -Wall -Wextra -g -O0 -fsanitize=thread -pthread demo_ub_data_race.c -o demo_ub_data_race && setarch -R ./demo_ub_data_race
gcc -std=c17 -Wall -Wextra -g -O0 -fsanitize=thread -pthread demo_ub_lock_order_inversion.c -o demo_ub_lock_order_inversion && setarch -R ./demo_ub_lock_order_inversion
```

Each file ends with an "Expected output" comment: what it prints on a 64-bit Linux PC. On a
32-bit microcontroller (Cortex-M), pointers and `long` are 4 bytes, so sizes can differ.
