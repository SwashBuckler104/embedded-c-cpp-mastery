# Rules for agent sessions in this repository

This is a public C/C++ course for embedded, systems and robotics engineers: lessons, runnable
examples, and practice exercises. **Simplicity for the learner comes first.** Every code file
is one plain standalone program with its own `main()`. A learner reads it, builds it with one
`gcc`/`g++` command, runs it, and learns from the output. No build system, no test framework,
no shared headers on the learner's path.

## Content rules

1. **Explain natively in C/C++ terms.** No framing through other programming languages and no
   comparison tables against them. CI greps for the names of one managed-runtime language and
   its VM (see `tools/check_repo.sh`), so never write them, not even as a passing example.
2. **C is C.** Embedded C lessons are `.c` files compiled as C17 with C idioms: `#define` or
   `static inline`, `<stdint.h>` types, `void *`, manual init/deinit, no C++ features. C++
   lessons are `.cpp` (C++20, noting where C++17 differs). Threads in C are standard C11
   `<threads.h>` (`thrd_create`, `mtx_lock`, `cnd_wait`, `call_once`): never `<pthread.h>`
   or `<semaphore.h>`. Semaphores, barriers and rwlocks are built from `mtx_t` + `cnd_t`.
   `mtx_t`/`cnd_t` have no static initialiser: init them in `main()` or an init function.
   Only the FreeRTOS POSIX port (topics 06-07) uses `-pthread`.
   Every `.cpp` file has `using namespace std;` after its includes, and code writes names
   without the `std::` prefix (`vector<int>`, `printf`, `memory_order_release`). Exercise and
   solution files drop it in comments too (task header, declarations, hints), so the text
   matches the code. Example headers, lessons and READMEs may say `std::` where it helps.
3. **Plain programs only.** No `TEST()` macros, no `CHECK_*`, no `emb_test.h`, no CMake for
   learners. Examples print what they demonstrate, with a short note on each line of output.
   Exercises check themselves with plain `printf` and `if`, printing `PASS`/`FAIL` lines (see
   the templates below). One file per program; a multi-file example is only for lessons that
   are about multiple translation units, and its README gives the full command.
4. **Strict code, simple commands.** Files must compile warning-free under
   `-Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion -Werror` on GCC and Clang
   (C++ also `-fno-exceptions -fno-rtti`, except in a lesson about exceptions or RTTI). The
   learner-facing command stays short: `gcc -std=c17 -Wall -Wextra -g file.c -o file && ./file`
   (exercises add `-fsanitize=address,undefined`). Avoid `#pragma` diagnostics in learner
   code. If a lesson wants the learner to *see* a warning, leave the code as is and add an
   `Expected warning: -W<name>` line in the header comment explaining it; the checker then
   requires that warning instead of failing on it. For a warning name only Clang knows
   (`-Wunsequenced`), write `Expected warning (clang): -W<name>`.
5. **Every claim is verified by code.** `tools/check_code.sh` builds every example, solution
   and exercise stub with GCC and Clang, plain and with ASan+UBSan (module 04 also TSan,
   except for C files: TSan in GCC 11 and Clang 14 crashes with C11 `<threads.h>`). So race
   demos, and exercises whose bug only TSan can show (memory ordering, invisible on x86), are
   C++ `std::thread` files whose learner command is `g++ -std=c++20 -Wall -Wextra -g
   -fsanitize=thread exercise.cpp -o exercise && setarch -R ./exercise`, and whose header
   says "done when every line says PASS and ThreadSanitizer prints no WARNING". It
   runs examples and solutions and fails on a non-zero exit, a sanitizer report, or a line
   starting with `FAIL`. Deliberate UB or races go in `examples/demo_ub_<name>.c|cpp` with an
   `EMB-EXPECT(<sanitizer>): <regex>` marker; the checker verifies the sanitizer really
   reports it. A demo that no sanitizer catches (uninitialised read, unsequenced writes,
   strict aliasing) has no marker: its header names the tool that does, and the checker
   only builds it. Extra flags a file needs (`-O0`, `-lm`, `-latomic`, ...) go in an
   `EMB-EXTRA-FLAGS: <flags>` comment, and in the file's build command. The checker adds no
   flags of its own, so a missing `-lm` fails there just as it would for the learner.
6. **Books are references, never sources to copy.** Write all explanations and exercises in
   your own words. Never quote MISRA/AUTOSAR rule text: describe the intent and name the rule
   area or category. Verify an edition and chapter before citing it. If you can't verify it,
   cite the book without a chapter.
7. **No external dependencies for core topics.** Topics that truly need FreeRTOS (POSIX
   port), Eigen or GoogleTest get a fetch script under `tools/`, pinned to a tag, and their
   README gives the exact build command. ROS 2 code lives in its own colcon workspace.
8. **Write for a beginner.** Plain words, short sentences, mental model first, ASCII diagrams
   of memory, stacks, registers or caches. Then code, then pitfalls, then interview questions.
   Explain jargon the first time it appears. Be concise and concrete.
9. **No personal context.** Nothing in the repository or in commit messages refers to a
   specific person, job search, employer, interview round or date. Companies and products may
   appear only as neutral technical examples. Write for any engineer.
10. House style: never use the em dash character; use `-`. Match the style of a file you edit.

## Layout

```
NN_module/README.md                     overview, topic checklist, prerequisites
NN_module/NN_topic/README.md            start here: study order + build/run commands
NN_module/NN_topic/lesson.md            the tutorial (template below)
NN_module/NN_topic/examples/README.md   table of examples + one build/run command per file
NN_module/NN_topic/examples/*.c|cpp     one standalone program each
NN_module/NN_topic/examples/<name>/     only when the lesson is about several translation
                                        units: main.c (header with the full command) + files
NN_module/NN_topic/examples/demo_ub_*   deliberate UB/race demos (run with sanitizers)
NN_module/NN_topic/exercises/README.md  table of exercises + how to build, run, check
NN_module/NN_topic/exercises/NN_<level>_<name>/
    exercise.c|cpp   task, stub, checks, hints: the learner edits this
    solution.c|cpp   reference solution with the SAME checks
04_concurrency_and_rtos/freertos/       FreeRTOSConfig.h, freertos_hooks.c, README (set-up)
```

Every folder a learner works in has a README.md with the exact commands for its files.
Exercise folders contain exactly those two files. The only exceptions:

- **Multi-file exercises**, when the topic is linkage or translation units and the bug
  cannot exist in one file (an `extern` after a `static` in the same file refers to the
  same internal object). The folder holds `exercise/` and `solution/`, each a complete
  program: `main.c` carries the task header, the CHECKS and the hints; the other files are
  the module under test. Command: `gcc ... *.c -o exercise && ./exercise` from inside it.
- **CMake exercises** (only in the CMake topic): `project/` sources, `exercise/CMakeLists.txt`
  with the task in `#` comments, `solution/CMakeLists.txt`.

A topic may also have an `arm/` folder of real bare-metal Cortex-M4 code. It is built, not
run: its README and file header give the plain `arm-none-eabi-gcc` command, using the
startup file and linker script in `03_memory_deep_dive/01_storage_layout/arm`, and the
checker cross-compiles it with the same recipe when the cross-compiler is installed.

Data or functions the learner's code needs (lookup tables, hardware hooks) go above
`YOUR CODE`; functions the CHECKS section provides get a prototype there too.

- Levels: `warmup` (5-10 min syntax fluency), `core` (15-40 min real embedded task),
  `interview` (whiteboard version, with follow-ups). Aim for 6-12 exercises per topic.
  Include find-the-bug and predict-the-output types.

### Example file template

```c
/*
 * name.c - one-line idea in plain words
 *
 * 2-6 lines: the mental model this program demonstrates.
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g name.c -o name && ./name
 */
#includes
helper functions (if any)
int main(void) {
    printf("--- 1. First idea ---\n");
    ... printf("value = %zu  (why it is that value)\n", ...);
    printf("\n--- 2. Second idea ---\n");
    ...
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. First idea ---
 *   ...
 */
```

- Print readable values with plain format specifiers (`%d`, `%u`, `%zu`, `%td`), not
  `%jd` with casts, and say on the line why the value is what it is. Lines stay under
  100 columns. Section titles are sentences ("--- 2. Assignment copies arrays ---").
- End the file with an `Expected output (64-bit Linux):` block when the output is the same
  on GCC and Clang and between runs; the checker diffs stdout against it. Leave it out
  (the README says so) when output depends on the compiler, addresses or the run. Never
  print `__FILE__` in a file with this block: it depends on the path given to gcc.
- Call a function in its own statement before printing a value it changes: the order of
  `printf` arguments is unspecified.

### Exercise file template (`exercise.c`)

```c
/*
 * Exercise NN - level (time) - Title
 *
 * TASK          what to write, with a small worked example
 * RULES         constraints (memory, edge cases, no UB)
 * BUILD AND RUN the exact command; "done when every line says PASS"
 */
#includes
/* ===================== YOUR CODE ===================== */
stub that compiles cleanly under the strict flags and prints FAIL (never crashes,
except a find-the-bug stub, whose crash under ASan is the point)
/* ============ CHECKS (no need to edit below) ============ */
static int failures; a small local check()/check_value() helper printing
"PASS  what" / "FAIL  what  got X, expected Y"; main() runs the cases and
returns failures ? 1 : 0
/* HINTS (read one at a time) ... FOLLOW-UP QUESTIONS ... */
```

`solution.c` has a short header (build command, approach, complexity, the bug for
find-the-bug), the solution code, then the CHECKS block copied unchanged with its marker
reading `(same as exercise.c)`. No hints.

**Predict-the-output exercises:** `exercise.c` is the program with a `/* guess: */` comment on
each printing line and the instruction not to run it first. `solution.c` is the same program
with the expected output in the header and a one-line reason on each line. A line with
undefined behaviour goes inside `#if 0`, so it is predicted but never run. They use the same
sanitizer build command as every other exercise.

**Quizzes** (match, true/false, read-a-report): a header with the numbered items and the
choices, then `/* === YOUR ANSWERS === */` holding `static const char *const answers[] =
{"?", /* 1: item */ ...};`, then CHECKS with `answer_hashes[]` (FNV-1a of the lower-cased,
whitespace-collapsed answer) and `check_answers()` printing PASS/FAIL per answer.
`solution.c` has the real answers, each with a one-line reason. **gdb hunts** put the
program to investigate above `YOUR ANSWERS`, under `/* === PROGRAM (read it, run it, debug
it: don't change it) === */`, and build with `-g -O0` and no sanitizer.

**Header code blocks:** the declarations the learner implements go in the header, indented
four spaces, with `//` comments on their own line above each declaration (never a trailing
comment that pushes the line past 100 columns). They document the behaviour; keep them even
though the declarations also appear in the code.

### Lesson template (`lesson.md`)

1. Why it matters (2-3 sentences, tied to firmware or robotics)
2. Mental model (what happens in memory and on the CPU, with an ASCII diagram)
3. Core concepts (short sections, each with a snippet from `examples/`)
4. Pitfalls and UB (what goes wrong, what the compiler or sanitizer says)
5. MISRA / CERT lens (guideline areas and their intent, paraphrased)
6. Interview questions (5-10, answers in `<details>`, core topics tagged `[CORE]`)
7. Exercises (table linking each `exercise.c`, with level and type, then a link to
   `exercises/README.md`)
8. Further reading (book + chapter or section, verified)

## FreeRTOS topics (module 04, topics 06 and 07)

- The kernel is not in the repository. `tools/fetch_freertos.sh` clones FreeRTOS-Kernel at a
  pinned tag into `04_concurrency_and_rtos/freertos/build/` (gitignored) and builds
  `libfreertos.a` from the kernel, the POSIX port and the course's `freertos_hooks.c`, with
  the course's `FreeRTOSConfig.h`. Rerun it after editing either file.
- Build commands add `-I../../freertos/build/include` and `../../freertos/build/libfreertos.a`
  (one more `../` from an exercise folder). The checker detects `#include "FreeRTOS.h"`,
  links the library, runs those files one at a time, and never under TSan.
- A lesson stops the kernel with `host_end_scheduler()` (declared in `FreeRTOSConfig.h`),
  never `vTaskEndScheduler()` directly: `vTaskStartScheduler()` then returns in `main()`,
  which prints the results. A task must never return.
- The tick is a host timer and task threads can start a tick or more late on a busy machine.
  Make printed results independent of that: `xTaskDelayUntil` instead of `vTaskDelay` for
  counts, timelines measured from a tick recorded inside a task, bursts spaced 10+ ticks
  apart. If a value still varies, print it but leave out the Expected output block.
- Stress-test timing-sensitive programs with `seq 100 | xargs -P 32 -I{} ./prog`, not with
  shell `&` jobs plus `wait`: zsh sends SIGCONT to jobs it sees as stopped, which cancels
  LeakSanitizer's stop-the-world at exit and hangs the program.

## Before every commit

```sh
tools/check_all.sh        # both checks below (builds FreeRTOS first if needed); CI runs the same
tools/check_code.sh       # every program: GCC + Clang, plain + ASan/UBSan (+ TSan in 04)
tools/check_repo.sh       # forbidden-word grep, em dash check, relative link check
```

- Every example and solution builds warning-free and runs clean on both compilers and every
  sanitizer. Every exercise stub compiles.
- Commits are small and focused. Messages say what changed and why. No agent co-author lines.
- Don't push unless the maintainer asks.

## Host environment notes

- Sanitized programs run under `setarch -R` in the checker, because Linux 6.x defaults to
  high mmap randomisation. That makes TSan abort ("unexpected memory mapping") and makes
  LLVM < 18 ASan crash intermittently at start-up. GCC's ASan works without it, which is why
  learner commands use `gcc`.
- The checker calls `clang`/`clang++`. On Ubuntu 22.04 that means the `clang` package
  (version 14).
