# Exercises: strict aliasing and type punning

Each folder has two files:

- `exercise.c` (`exercise.cpp` in the C++ exercise 06): the task is in the comment at the
  top. Write your code where it says `YOUR CODE` (or `YOUR ANSWERS`). Hints are at the
  bottom of the file.
- `solution.c` (or `solution.cpp`): a reference answer. Try the exercise first.

Do them in order. Warm-ups take 5-10 minutes, core exercises 15-40, and interview
exercises are whiteboard-style problems with follow-up questions.

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | write code | [Float bits without UB](01_warmup_float_bits/exercise.c) |
| 02 | warm-up | quiz | [Defined or undefined?](02_warmup_aliasing_quiz/exercise.c) |
| 03 | core | write code | [The famous inverse square root, without UB](03_core_fast_inverse_sqrt/exercise.c) |
| 04 | core | find the bug | [The Internet checksum that casts its buffer](04_core_find_bug_internet_checksum/exercise.c) |
| 05 | core | write code | [Decompose and classify an IEEE-754 float with a union](05_core_classify_float_union/exercise.c) |
| 06 | interview | write code | [Implement `bit_cast` in C++ (pre-C++20)](06_interview_cpp_bit_cast/exercise.cpp) |

## Build and run

Go into the exercise folder, then:

```sh
cd 01_warmup_float_bits
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise -lm && ./exercise
```

A few exercises need a different command. It is also at the top of each file:

| # | Command |
|---|---|
| 02 | `gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise` |
| 04 | `gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise` |
| 06 | `g++ -std=c++20 -Wall -Wextra -g -fsanitize=address,undefined exercise.cpp -o exercise && ./exercise` |

**Write-code and find-the-bug exercises** print one line per check, `PASS` or `FAIL`.
Keep editing until every line says `PASS`. If the program stops with an
`AddressSanitizer` or `runtime error` report, your code read or wrote memory it
shouldn't have. The report names the line.

**Quizzes:** fill in the `answers[]` array near the top of the file, then build and
run. Each answer prints `PASS` or `FAIL`. The checks compare a hash of your answer, so
the file doesn't give the answers away. `solution.c` has them, with the reasons.

To run the reference solution, use the same command with `solution.c` (or
`solution.cpp`):

```sh
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution -lm && ./solution
```
