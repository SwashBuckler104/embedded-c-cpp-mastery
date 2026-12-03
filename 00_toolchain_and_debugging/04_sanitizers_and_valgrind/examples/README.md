# Examples: sanitizers and Valgrind

| File | What it shows |
|---|---|
| [asan_aware_pool.c](asan_aware_pool.c) | ASan can't see bugs inside a custom memory pool until the pool tells it which blocks are free |

## Build and run

Build `asan_aware_pool.c` twice, with and without ASan, and compare the two outputs:

```sh
gcc -std=c17 -Wall -Wextra -g -fsanitize=address asan_aware_pool.c -o asan_aware_pool && ./asan_aware_pool
gcc -std=c17 -Wall -Wextra -g asan_aware_pool.c -o asan_aware_pool && ./asan_aware_pool
```

## Deliberate bugs

The `demo_ub_*` programs contain a bug on purpose. Each one stops with a sanitizer report:
read it, then find the line it names. The comment at the top of each file shows what the
report looks like and explains it.

| File | The bug |
|---|---|
| [demo_ub_double_free.c](demo_ub_double_free.c) | The same block is freed twice |
| [demo_ub_stack_use_after_scope.c](demo_ub_stack_use_after_scope.c) | A pointer to a local variable is used after its block ended |
| [demo_ub_leak.c](demo_ub_leak.c) | Memory that is never freed, found by LeakSanitizer at exit |

```sh
gcc -std=c17 -Wall -Wextra -g -O0 -fsanitize=address,undefined demo_ub_double_free.c -o demo_ub_double_free && ./demo_ub_double_free
gcc -std=c17 -Wall -Wextra -g -O0 -fsanitize=address,undefined demo_ub_stack_use_after_scope.c -o demo_ub_stack_use_after_scope && ./demo_ub_stack_use_after_scope
gcc -std=c17 -Wall -Wextra -g -O0 -fsanitize=address,undefined demo_ub_leak.c -o demo_ub_leak && ./demo_ub_leak
```

To see the same bugs through Valgrind instead (`sudo apt install valgrind`), build without
`-fsanitize` and run, for example, `valgrind --leak-check=full ./demo_ub_leak`.
