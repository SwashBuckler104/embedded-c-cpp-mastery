# Rules for agent sessions in this repository

This is a public C/C++ course for embedded, systems and robotics engineers: lessons, runnable
examples, and practice exercises with automated tests.

## Content rules

1. **Explain natively in C/C++ terms.** No framing through other programming languages and no
   comparison tables against them. CI greps for the names of one managed-runtime language and
   its VM (see `tools/check_repo.sh`), so never write them, not even as a passing example.
2. **C is C.** Embedded C lessons are `.c` files compiled as C17 with C idioms: `#define` or
   `static inline`, `<stdint.h>` types, `void *`, manual init/deinit, no C++ features. C++
   lessons are `.cpp` (C++20, noting where C++17 differs).
3. **Strict builds.** `-Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion -Werror`.
   C++ adds `-fno-exceptions -fno-rtti`, except in a lesson that is about exceptions or RTTI.
   Settings live in `cmake/EmbCourse.cmake`. Don't weaken them per file. If a demo needs a
   warning off to show a mistake, use a scoped `#pragma ... diagnostic` with a comment that
   explains why.
4. **Every claim is verified by code.** Examples and reference solutions compile with GCC and
   Clang and run clean under ASan+UBSan. Concurrency code also runs clean under TSan.
   Deliberate UB or races go in `examples/demo_ub_<name>.c|cpp`. These are excluded from the
   clean runs. Add an `EMB-EXPECT(<sanitizer>): <regex>` marker so CTest verifies the
   sanitizer really reports what the lesson says.
5. **Books are references, never sources to copy.** Write all explanations and exercises in
   your own words. Never quote MISRA/AUTOSAR rule text: describe the intent and name the rule
   area or category. Verify an edition and chapter before citing it. If you can't verify it,
   cite the book without a chapter.
6. **No external dependencies in the core build.** The test harness is `common/test/`.
   FreeRTOS (POSIX port), Eigen and GoogleTest come in through CMake `FetchContent`, pinned to
   a tag, behind an option, only for the modules that need them. ROS 2 code lives in its own
   colcon workspace and is never part of the core CMake build.
7. **Write for a learner.** Mental model first, with ASCII diagrams of memory, stacks,
   registers or caches. Then code, then pitfalls, then interview questions. Be concise and
   concrete.
8. **No personal context.** Nothing in the repository or in commit messages refers to a
   specific person, job search, employer, interview round or date. Companies and products may
   appear only as neutral technical examples. Write for any engineer.
9. House style: never use the em dash character; use `-`. Match the style of a file you edit.

## Layout and conventions

```
NN_module/README.md                    overview, topic checklist, prerequisites
NN_module/NN_topic/lesson.md           the tutorial (template below)
NN_module/NN_topic/examples/*.c|cpp    one self-checking program each (TEST() + CHECKs)
NN_module/NN_topic/examples/<dir>/     multi-file example, built as one program
NN_module/NN_topic/examples/demo_ub_*  deliberate UB/race demos (not part of clean runs)
NN_module/NN_topic/exercises/NN_<level>_<name>/
    README.md      problem statement, signature, constraints, complexity, hint ladder
    test.c|cpp     the ONE test file, shared by the stub and the solution
    exercise.c|cpp stub that compiles cleanly and fails its tests
    solution.c|cpp reference solution
    api.h|hpp      optional shared declarations
    exercise/ solution/      instead of the single files, for multi-file or per-variant headers
    answer.txt solution.txt  instead of code, for predict-the-output and quiz exercises
NN_module/NN_topic/arm/CMakeLists.txt  optional bare-metal targets (arm-cross preset only)
```

- Levels: `warmup` (5-10 min syntax fluency), `core` (20-40 min real embedded task),
  `interview` (whiteboard version, with follow-ups). Aim for 6-12 exercises per topic. Include
  find-the-bug and predict-the-output types.
- Hint ladders go in `<details>` blocks.
- Targets and tests are discovered automatically:
  `exm_<NN>_<topic>_<name>` (label `example`), `ex_...` (label `exercise`), `sol_...` (label
  `solution`), `demo_ub_...` (label `demo_ub`). Module 04 example and solution tests also get
  the `tsan` label.
- Predict-the-output tests run the snippet themselves and compare with the answer file via
  `CHECK_ANSWER_TEXT`. Quizzes store FNV-1a hashes of the expected lines
  (`tools/hash_answers.py`) and use `CHECK_ANSWER_HASHES`.
- An exercise or example that includes `FreeRTOS.h` is only built with
  `-DEMB_WITH_FREERTOS=ON`.

### Lesson template (`lesson.md`)

1. Why it matters (2-3 sentences, tied to firmware or robotics)
2. Mental model (what happens in memory and on the CPU, with an ASCII diagram)
3. Core concepts (short sections, each with a snippet from `examples/`)
4. Pitfalls and UB (what goes wrong, what the compiler or sanitizer says)
5. MISRA / CERT lens (guideline areas and their intent, paraphrased)
6. Interview questions (5-10, answers in `<details>`, core topics tagged `[CORE]`)
7. Exercises (table of links with level and type)
8. Further reading (book + chapter or section, verified)

## Before every commit

```sh
tools/check_all.sh        # GCC + Clang: debug, asan-ubsan, tsan (+ WITH_FREERTOS=1)
tools/check_repo.sh       # forbidden-word grep, em dash check, relative link check
```

- All example and solution tests are green on both compilers and every sanitizer. Every
  exercise stub compiles.
- Commits are small and focused. Messages say what changed and why. No agent co-author lines.
- Don't push unless the maintainer asks.

## Host environment notes

- Sanitizer presets run tests under `setarch -R`, because Linux 6.x defaults to high mmap
  randomisation. That makes TSan abort ("unexpected memory mapping") and makes LLVM < 18 ASan
  crash intermittently at start-up.
- The Clang presets call `clang`/`clang++`. On Ubuntu 22.04 that means the `clang` package
  (version 14).
