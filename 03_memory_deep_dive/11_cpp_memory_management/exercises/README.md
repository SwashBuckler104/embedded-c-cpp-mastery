# Exercises: the C++ angle

Each folder has two files:

- `exercise.cpp`: the task is in the comment at the top. Write your code where it says
  `YOUR CODE` (or `YOUR ANSWERS`). Hints are at the bottom of the file.
- `solution.cpp`: a reference answer. Try the exercise first.

Do them in order. Warm-ups take 5-10 minutes, core exercises 15-40, and interview
exercises are whiteboard-style problems with follow-up questions.

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | predict the output | [When do objects live and die?](01_warmup_predict_lifetimes/exercise.cpp) |
| 02 | warm-up | write code | [A scope guard for cleanup without exceptions](02_warmup_scope_exit/exercise.cpp) |
| 03 | core | write code | [A move-only buffer lease (the rule of five)](03_core_move_only_lease/exercise.cpp) |
| 04 | core | write code | [`unique_ptr` with a custom deleter for C driver handles](04_core_unique_ptr_c_handles/exercise.cpp) |
| 05 | core | write code | [Prove it doesn't touch the heap: a tracking `memory_resource`](05_core_pmr_tracking_resource/exercise.cpp) |
| 06 | core | find the bug | [The deferred driver object](06_core_find_bug_deferred_init/exercise.cpp) |
| 07 | interview | write code | [Write a `StaticVector<T, N>`](07_interview_static_vector/exercise.cpp) |

## Build and run

Go into the exercise folder, then:

```sh
cd 01_warmup_predict_lifetimes
g++ -std=c++20 -Wall -Wextra -g -fsanitize=address,undefined exercise.cpp -o exercise && ./exercise
```

**Write-code and find-the-bug exercises** print one line per check, `PASS` or `FAIL`.
Keep editing until every line says `PASS`. If the program stops with an
`AddressSanitizer` or `runtime error` report, your code read or wrote memory it
shouldn't have. The report names the line.

**Predict-the-output exercises:** don't run them first. Write your guess next to each
line, then run and compare. `solution.cpp` explains every answer.

To run the reference solution, use the same command with `solution.cpp`:

```sh
g++ -std=c++20 -Wall -Wextra -g -fsanitize=address,undefined solution.cpp -o solution && ./solution
```
