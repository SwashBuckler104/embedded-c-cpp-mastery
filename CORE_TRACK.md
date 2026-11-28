# Core track: how to use it

The core track is the 18 `[CORE]` topics in modules 01-04, plus
[11_interview_prep/core_topics](11_interview_prep/core_topics/README.md).

## Scope

Only these topics. Other topics in modules 00-04 (marked without `[CORE]`) are not part of it.

| Module | Topic | Exercises |
|---|---|---|
| 01 C foundations | [03 Pointers and arrays](01_c_foundations/03_pointers_and_arrays/lesson.md) | 8 |
| | [05 `const`, `volatile`, declarations](01_c_foundations/05_const_volatile_declarations/lesson.md) | 7 |
| | [08 `static`, `extern`, linkage](01_c_foundations/08_static_extern_linkage/lesson.md) | 7 |
| | [10 Undefined behaviour](01_c_foundations/10_undefined_behaviour/lesson.md) | 7 |
| 02 Embedded C | [01 Bit manipulation](02_embedded_c/01_bit_manipulation/lesson.md) | 9 |
| | [02 Endianness and serialisation](02_embedded_c/02_endianness_and_serialisation/lesson.md) | 8 |
| 03 Memory | [01 Storage layout (stack, heap, .data, .bss, linker script)](03_memory_deep_dive/01_storage_layout/lesson.md) | 6 |
| | [03 Alignment and padding](03_memory_deep_dive/03_alignment_and_padding/lesson.md) | 7 |
| | [04 `memcpy` and `memmove`](03_memory_deep_dive/04_memcpy_memmove/lesson.md) | 8 |
| | [05 Strict aliasing and type punning](03_memory_deep_dive/05_strict_aliasing_and_type_punning/lesson.md) | 6 |
| | [06 `malloc` internals](03_memory_deep_dive/06_malloc_internals/lesson.md) | 8 |
| | [07 Pools and arenas](03_memory_deep_dive/07_pools_and_arenas/lesson.md) | 7 |
| 04 Concurrency and RTOS | [01 Threads, mutexes, condition variables](04_concurrency_and_rtos/01_threads_mutexes_condvars/lesson.md) | 7 |
| | [02 `volatile` is not atomic](04_concurrency_and_rtos/02_volatile_is_not_atomic/lesson.md) | 6 |
| | [03 Atomics and the memory model](04_concurrency_and_rtos/03_atomics_and_memory_model/lesson.md) | 7 |
| | [04 Lock-free queues](04_concurrency_and_rtos/04_lock_free_queues/lesson.md) | 7 |
| | [06 FreeRTOS tasks and scheduling](04_concurrency_and_rtos/06_freertos_tasks_and_scheduling/lesson.md) | 6 |
| | [07 FreeRTOS sync and IPC](04_concurrency_and_rtos/07_freertos_sync_and_ipc/lesson.md) | 7 |
| 11 Interview prep | [Core topics summary](11_interview_prep/core_topics/README.md) and [mock interview](11_interview_prep/core_topics/mock_interview.md) | - |

18 topics, 128 exercises (31 at interview level).

## Setup

```sh
cmake --preset asan-ubsan && cmake --build --preset asan-ubsan
cmake --preset tsan       && cmake --build --preset tsan          # module 04
cmake --preset freertos   && cmake --build --preset freertos      # FreeRTOS topics
```

## Daily loop

1. Read one topic's `lesson.md`. Answer its interview questions out loud before opening the answers.
2. Open an exercise, read its `README.md`, and write code in `exercise.c` (or `.cpp`).
3. Run its test:
   ```sh
   ctest --preset asan-ubsan -R ex_03_memcpy_memmove_03 --output-on-failure
   ```
4. Stuck? Open the hints one at a time. Look at `solution.c` only after the test passes, or after 40 minutes.
5. Reset an exercise with `git checkout -- <path>/exercise.c`.

## Useful commands

```sh
ctest --preset asan-ubsan -L exercise -R interview          # all interview-level exercises
ctest --preset tsan -L exercise -R ex_04_                    # concurrency exercises under TSan
ctest --preset freertos -L exercise -R freertos             # FreeRTOS exercises
ctest --preset asan-ubsan -L exercise -R pointers_and_arrays  # one topic
```

## Order

1. [01 C foundations](01_c_foundations/README.md): pointers, const/volatile, linkage, UB
2. [02 Embedded C](02_embedded_c/README.md): bits, endianness
3. [03 Memory](03_memory_deep_dive/README.md): layout, alignment, memmove, aliasing, malloc, pools
4. [04 Concurrency and RTOS](04_concurrency_and_rtos/README.md): threads, atomics, lock-free queues, FreeRTOS
5. [Core topics summary](11_interview_prep/core_topics/README.md), then the
   [45-minute mock interview](11_interview_prep/core_topics/mock_interview.md) with a timer

Finished when every interview-level exercise passes from a blank file and the mock scores 2 in every section.
