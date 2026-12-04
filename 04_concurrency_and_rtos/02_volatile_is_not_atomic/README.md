# `volatile` is not atomic, and not a barrier

What volatile really promises (every access happens, in order, for the compiler) and what it
doesn't (atomicity, ordering for other cores). Lost updates on a shared counter, ISR
critical sections, reading a 64-bit timer on a 32-bit core, and GPIO set/reset registers.

## How to study this topic

1. **Read** [lesson.md](lesson.md): the explanation, with diagrams.
2. **Run the examples** in [examples/](examples/). Each one is a short program: read the
   code, build it, run it, and compare the output with what the code says.
3. **Do the exercises** in [exercises/](exercises/). Each folder has two files:
   `exercise.c` (you edit this one) and `solution.c` (look at it only after you've tried).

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

TSan works with C++ `thread` objects. With C11 `<threads.h>` on GCC 11 and Clang 14 it crashes
as soon as a thread starts, so the C files in this topic are not built with it. Check a C++
file like this:

```sh
g++ -std=c++20 -Wall -Wextra -g -fsanitize=thread exercise.cpp -o exercise && setarch -R ./exercise
```

`setarch -R` turns off address randomisation for that one run. TSan needs it on Linux 6.x
with older compilers; without it, TSan stops with "unexpected memory mapping".

Exercise 03 is C++ for this reason: the bug never shows on an x86 PC, only under TSan. The
header gives the TSan command.

Every file also has its exact build command in the comment at the top.
