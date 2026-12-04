# The C++ angle

How C++ manages memory without a garbage collector or a heap: RAII guards, the rule of five,
unique_ptr with custom deleters for pools and C handles, placement new and std::launder, and
std::pmr arenas.

## How to study this topic

1. **Read** [lesson.md](lesson.md): the explanation, with diagrams.
2. **Run the examples** in [examples/](examples/). Each one is a short program: read the
   code, build it, run it, and compare the output with what the code says.
3. **Do the exercises** in [exercises/](exercises/). Each folder has two files:
   `exercise.cpp` (you edit this one) and `solution.cpp` (look at it only after you've tried).

## Build and run any file

```sh
g++ -std=c++20 -Wall -Wextra -g file.cpp -o file && ./file
```

For exercises, also add `-fsanitize=address,undefined`. Then reading past the end of an
array, or other undefined behaviour, stops the program with a clear report instead of
silently giving wrong answers:

```sh
g++ -std=c++20 -Wall -Wextra -g -fsanitize=address,undefined exercise.cpp -o exercise && ./exercise
```

Every file also has its exact build command in the comment at the top.
