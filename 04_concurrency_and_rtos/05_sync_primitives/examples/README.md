# Examples: semaphores, barriers, read-write locks and spinlocks

Each file is one small program. Read the code first, guess what it will print, then build
and run it from this folder.

| File | What it shows |
|---|---|
| [cpp20_sync.cpp](cpp20_sync.cpp) | The C++20 synchronisation tools: latch, barrier, semaphore, shared_mutex |
| [rwlock_config.c](rwlock_config.c) | A read-write lock guarding a table that is read often and written rarely |
| [semaphores.c](semaphores.c) | A semaphore is a counter of permits with a wait-and-take operation |
| [single_core_spin_model.c](single_core_spin_model.c) | Why spinning on a lock is wrong on a single core |

## Build and run

```sh
g++ -std=c++20 -Wall -Wextra -g -pthread cpp20_sync.cpp -o cpp20_sync && ./cpp20_sync
gcc -std=c17 -Wall -Wextra -g -pthread rwlock_config.c -o rwlock_config && ./rwlock_config
gcc -std=c17 -Wall -Wextra -g -pthread semaphores.c -o semaphores && ./semaphores
gcc -std=c17 -Wall -Wextra -g single_core_spin_model.c -o single_core_spin_model && ./single_core_spin_model
```

Each file ends with an "Expected output" comment: what it prints on a 64-bit Linux PC. On a
32-bit microcontroller (Cortex-M), pointers and `long` are 4 bytes, so sizes can differ.
