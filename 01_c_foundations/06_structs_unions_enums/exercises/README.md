# Exercises: structs, unions, enums and bit-fields

Each folder has two files:

- `exercise.c`: the task is in the comment at the top. Write your code where it says
  `YOUR CODE` (or `YOUR ANSWERS`). Hints are at the bottom of the file.
- `solution.c`: a reference answer. Try the exercise first.

Do them in order. Warm-ups take 5-10 minutes, core exercises 15-40, and interview
exercises are whiteboard-style problems with follow-up questions.

| # | Level | Type | Exercise |
|---|---|---|---|
| 01 | warm-up | predict the output | [Initialisation and copying](01_warmup_predict_init_and_copy/exercise.c) |
| 02 | warm-up | write code | [Enum to string with a checked lookup table](02_warmup_enum_names_table/exercise.c) |
| 03 | core | write code | [Dispatch tagged-union messages into robot state](03_core_tagged_union_messages/exercise.c) |
| 04 | core | find the bug | [The rollback that doesn't roll back](04_core_find_bug_shallow_copy/exercise.c) |
| 05 | core | write code | [Variable-length packets with a flexible array member](05_core_flexible_array_packet/exercise.c) |
| 06 | core | find the bug | [The mode byte from the wire](06_core_find_bug_enum_from_wire/exercise.c) |
| 07 | interview | quiz | [structs, unions, enums and bit-fields](07_interview_struct_union_quiz/exercise.c) |
| 08 | interview | write code | [Linked list operations with a pointer to a pointer](08_interview_linked_list/exercise.c) |

## Build and run

Go into the exercise folder, then:

```sh
cd 01_warmup_predict_init_and_copy
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
```

**Write-code and find-the-bug exercises** print one line per check, `PASS` or `FAIL`.
Keep editing until every line says `PASS`. If the program stops with an
`AddressSanitizer` or `runtime error` report, your code read or wrote memory it
shouldn't have. The report names the line.

**Quizzes:** fill in the `answers[]` array near the top of the file, then build and
run. Each answer prints `PASS` or `FAIL`. The checks compare a hash of your answer, so
the file doesn't give the answers away. `solution.c` has them, with the reasons.

**Predict-the-output exercises:** don't run them first. Write your guess next to each
line, then run and compare. `solution.c` explains every answer.

To run the reference solution, use the same command with `solution.c`:

```sh
gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
```
