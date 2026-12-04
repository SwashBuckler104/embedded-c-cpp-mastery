# Threads, mutexes and condition variables

How two threads share data safely: data races and why they are undefined behaviour, mutexes
and critical sections, condition variables with predicate loops, and deadlock with the lock-
ordering rule that prevents it. In C (pthreads) and C++ (std::thread).

## How to study this topic

1. **Read** [lesson.md](lesson.md): the explanation, with diagrams.
2. **Run the examples** in [examples/](examples/). Each one is a short program: read the
   code, build it, run it, and compare the output with what the code says.
3. **Do the exercises** in [exercises/](exercises/). Each folder has two files:
   `exercise.c` (you edit this one) and `solution.c` (look at it only after you've tried).
   A few C++ exercises use `exercise.cpp` and `solution.cpp`.

## Build and run any file

Programs with threads need `-pthread`:

```sh
gcc -std=c17 -Wall -Wextra -g -pthread file.c -o file && ./file
g++ -std=c++20 -Wall -Wextra -g -pthread file.cpp -o file && ./file
```

For exercises, also add `-fsanitize=address,undefined`. Then reading past the end of an
array, or other undefined behaviour, stops the program with a clear report instead of
silently giving wrong answers:

```sh
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined -pthread exercise.c -o exercise && ./exercise
```

## Find data races with ThreadSanitizer

AddressSanitizer does not see data races. ThreadSanitizer (TSan) does: it watches every
memory access and reports two threads touching the same variable with nothing ordering
them. TSan cannot be combined with AddressSanitizer, so build a second time:

```sh
gcc -std=c17 -Wall -Wextra -g -fsanitize=thread -pthread exercise.c -o exercise && setarch -R ./exercise
```

`setarch -R` turns off address randomisation for that one run. TSan needs it on Linux 6.x
with older compilers; without it, TSan stops with "unexpected memory mapping".

Every file also has its exact build command in the comment at the top.
