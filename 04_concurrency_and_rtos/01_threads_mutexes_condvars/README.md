# Threads, mutexes and condition variables

How two threads share data safely: data races and why they are undefined behaviour, mutexes
and critical sections, condition variables with predicate loops, and deadlock with the lock-
ordering rule that prevents it. In C (C11 `<threads.h>`) and C++ (`std::thread`).

## How to study this topic

1. **Read** [lesson.md](lesson.md): the explanation, with diagrams.
2. **Run the examples** in [examples/](examples/). Each one is a short program: read the
   code, build it, run it, and compare the output with what the code says.
3. **Do the exercises** in [exercises/](exercises/). Each folder has two files:
   `exercise.c` (you edit this one) and `solution.c` (look at it only after you've tried).
   A few C++ exercises use `exercise.cpp` and `solution.cpp`.

## Build and run any file

Threads are part of the C and C++ standard libraries, so no extra flag is needed:

```sh
gcc -std=c17 -Wall -Wextra -g file.c -o file && ./file
g++ -std=c++20 -Wall -Wextra -g file.cpp -o file && ./file
```

For exercises, also add `-fsanitize=address,undefined`. Then reading past the end of an
array, or other undefined behaviour, stops the program with a clear report instead of
silently giving wrong answers:

```sh
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
```

## Find data races with ThreadSanitizer

AddressSanitizer does not see data races. ThreadSanitizer (TSan) does: it watches every
memory access and reports two threads touching the same variable with nothing ordering
them. TSan cannot be combined with AddressSanitizer, so it is a separate build.

TSan works with C++ `std::thread`. With C11 `<threads.h>` on GCC 11 and Clang 14 it crashes
as soon as a thread starts, so the C files in this topic are not built with it. Check a C++
file like this:

```sh
g++ -std=c++20 -Wall -Wextra -g -fsanitize=thread exercise.cpp -o exercise && setarch -R ./exercise
```

`setarch -R` turns off address randomisation for that one run. TSan needs it on Linux 6.x
with older compilers; without it, TSan stops with "unexpected memory mapping".

The `demo_ub_*.cpp` examples show the reports it prints.

Every file also has its exact build command in the comment at the top.
