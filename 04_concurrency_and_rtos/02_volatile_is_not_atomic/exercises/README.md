# Exercises: `volatile` is not atomic, and not a barrier

Each folder has two files:

- `exercise.c` (`exercise.cpp` in the C++ exercise 03): the task is in the comment at the top.
  Write your code where it says `YOUR CODE` (or `YOUR ANSWERS`). Hints are at the
  bottom of the file.
- `solution.c` (or `solution.cpp`): a reference answer. Try the exercise first.

Do them in order. Warm-ups take 5-10 minutes, core exercises 15-40, and interview
exercises are whiteboard-style problems with follow-up questions.

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | write code | [An atomic event counter with read-and-clear](01_warmup_atomic_hit_counter/exercise.c) |
| 02 | warm-up | quiz | [What does volatile guarantee?](02_warmup_volatile_quiz/exercise.c) |
| 03 | core | find the bug | [Publishing data with a volatile flag](03_core_find_bug_ready_flag/exercise.cpp) |
| 04 | core | write code | [Read a 64-bit timer through two 32-bit registers](04_core_read_64bit_timer/exercise.c) |
| 05 | core | write code | [Share a counter with an ISR: the critical section](05_core_isr_event_counter_critical_section/exercise.c) |
| 06 | interview | find the bug | [An LED that switches the motor off](06_interview_find_bug_gpio_rmw_race/exercise.c) |

## Build and run

Go into the exercise folder, then:

```sh
cd 01_warmup_atomic_hit_counter
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
```

A few exercises need a different command. It is also at the top of each file:

| # | Command |
|---|---|
| 03 | `g++ -std=c++20 -Wall -Wextra -g -fsanitize=thread exercise.cpp -o exercise && setarch -R ./exercise` |

The ThreadSanitizer exercises are done when every line says `PASS` and ThreadSanitizer
prints no `WARNING`.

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
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
```
