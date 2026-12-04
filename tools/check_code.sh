#!/usr/bin/env bash
# Maintainer check for every program in the course (learners never need this).
#
#   tools/check_code.sh                  # every topic
#   tools/check_code.sh 01_c_foundations/03_pointers_and_arrays   # one topic (or module)
#
# A topic is a folder NN_module/NN_topic with a README.md. For every file:
#   examples/*.c|cpp            strict build, GCC + Clang, plain + ASan/UBSan
#                               (+ TSan in module 04, except C11 <threads.h>
#                               programs), must run clean, exit 0,
#                               and print no line starting with FAIL; if it
#                               ends with an "Expected output" comment block,
#                               stdout must match that block exactly
#   exercises/*/solution.c|cpp  same as examples
#   exercises/*/exercise.c|cpp  strict build only (the stub is meant to fail)
#   examples/<dir>/, exercises/*/exercise/ and solution/ folders: all the
#                               .c/.cpp files in the folder form one program;
#                               a folder with a CMakeLists.txt is a CMake project:
#                               configure + build + ctest (exercise: configure only)
#   arm/                        bare-metal Cortex-M4 code: cross-compiled with
#                               arm-none-eabi-gcc (skipped if it isn't installed)
#   examples/demo_ub_*.c|cpp    built with the sanitizer named in its
#                               "EMB-EXPECT(<sanitizer>): <regex>" marker, must
#                               print a report matching <regex>. A demo without
#                               one (no sanitizer catches it) must still build.
#
# Markers inside a source file:
#   Expected warning: -W<name>  the learner is meant to see this warning: it is
#                               not an error here, but GCC must report it
#   Expected warning (clang): -W<name>
#                               the same for a warning name only Clang knows
#                               (GCC rejects unknown -Wno-error= options)
#   EMB-EXTRA-FLAGS: <flags>    extra compiler/linker flags for this file
#
# Files that #include "FreeRTOS.h" link the kernel that tools/fetch_freertos.sh
# builds into 04_concurrency_and_rtos/freertos/build/. They run one at a time
# after everything else (the POSIX port's timing is wall-clock, so a loaded
# machine distorts it) and never under TSan (the port switches tasks with
# signals, which TSan does not model). Without the library they are skipped,
# with a note.
#
# Sanitized programs run under `setarch -R`: on Linux 6.x the default mmap
# randomisation makes TSan abort and LLVM < 18 ASan crash at start-up.
set -uo pipefail
cd "$(dirname "$0")/.."

OUT=build/check_code
rm -rf "$OUT"
mkdir -p "$OUT"
RTOS=04_concurrency_and_rtos/freertos/build
export RTOS

export ASAN_OPTIONS=detect_stack_use_after_return=1:strict_string_checks=1:detect_leaks=1
export UBSAN_OPTIONS=print_stacktrace=1:halt_on_error=1
export TSAN_OPTIONS=halt_on_error=1:second_deadlock_stack=1

# check_one <source> <role: example|solution|exercise|demo_ub>
# Prints one line per failure; exit status 1 if anything failed.
check_one() {
  local src="$1" role="$2" fail=0
  local lang std base cc cxx
  local -a extra=() nowarn=() expect_warn=()
  local -a STRICT=(-Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion -Werror)
  local -a ASAN=(-fsanitize=address,undefined,float-cast-overflow
                 -fno-sanitize-recover=undefined,float-cast-overflow -fno-omit-frame-pointer -O1 -g)
  local -a TSAN=(-fsanitize=thread -fno-omit-frame-pointer -O1 -g)
  # A directory is one program made of all the .c/.cpp files in it.
  local -a srcs=()
  if [[ -d "$src" ]]; then
    srcs=("$src"/*.c "$src"/*.cpp)
    local -a found=()
    for f in "${srcs[@]}"; do [[ -e "$f" ]] && found+=("$f"); done
    srcs=("${found[@]}")
  else
    srcs=("$src")
  fi
  local all="$OUT/$(echo "${src%.*}" | tr '/' '_').all"
  base="$OUT/$(echo "${src%.*}" | tr '/' '_')"
  cat "${srcs[@]}" >"$all"
  case "${srcs[*]}" in
    *.cpp*) lang=cxx; std=(-std=c++20 -fno-exceptions -fno-rtti) ;;
    *) lang=c; std=(-std=c17) ;;
  esac

  local w
  while read -r w; do
    nowarn+=("-Wno-error=${w#-W}")
    expect_warn+=("$w")
  done < <(sed -n 's/.*Expected warning: \(-W[a-z0-9-]*\).*/\1/p' "$all")
  # "Expected warning (clang): -Wname" is for warning names only Clang knows.
  local -a nowarn_clang=()
  while read -r w; do
    nowarn_clang+=("-Wno-error=${w#-W}")
  done < <(sed -n 's/.*Expected warning (clang): \(-W[a-z0-9-]*\).*/\1/p' "$all")
  local flags
  flags="$(sed -n 's/.*EMB-EXTRA-FLAGS:[ ]*\(.*\)$/\1/p' "$all" | sed 's/[ ]*\*\/.*$//')"
  local -a libs=()
  if [[ -n "$flags" ]]; then
    # Libraries (-lm, -latomic) go after the sources, as in the learner's command:
    # the linker only pulls in what earlier files need.
    local -a words=()
    read -r -a words <<<"$flags"
    for w in "${words[@]}"; do
      if [[ $w == -l* ]]; then libs+=("$w"); else extra+=("$w"); fi
    done
  fi
  local rtos=0
  if grep -q '#include "FreeRTOS.h"' "$all"; then
    rtos=1
    extra+=(-isystem "$RTOS/include")
    libs=("$RTOS/libfreertos.a" -pthread "${libs[@]}")   # the POSIX port runs each task on a pthread
  fi

  # Optional "Expected output" comment block at the end of an example: its
  # lines (after " *   ") must equal what the program prints on stdout.
  local expected="$base.expected"
  awk '/^ \* Expected output/ {on=1; next} on && /^ \*\// {on=0} on {
         sub(/^ \*/, ""); sub(/^   /, ""); sub(/[[:space:]]+$/, ""); print }' "$all" >"$expected"

  local mod="${src:0:2}"
  local -a modes=(plain asan)
  # C11 <threads.h> programs never run under TSan: the TSan runtimes of GCC 11 and
  # Clang 14 do not intercept thrd_create and crash in the new thread.
  local c11threads=0
  grep -q '#include <threads.h>' "$all" && c11threads=1
  [[ "$mod" == 04 && $rtos -eq 0 && $c11threads -eq 0 ]] && modes+=(tsan)

  for comp in gcc clang; do
    if [[ $lang == cxx ]]; then cc=${comp/gcc/g++}; cc=${cc/clang/clang++}; else cc=$comp; fi
    # Some expected warnings are GCC-only (-Wformat-truncation): Clang must not
    # reject the matching -Wno-error= flag as unknown.
    local -a nowarn_cc=("${nowarn[@]}")
    [[ $comp == clang ]] && nowarn_cc+=("${nowarn_clang[@]}")
    [[ $comp == clang && ${#nowarn_cc[@]} -gt 0 ]] && nowarn_cc+=(-Wno-unknown-warning-option)
    for mode in "${modes[@]}"; do
      local -a san=()
      [[ $mode == asan ]] && san=("${ASAN[@]}")
      [[ $mode == tsan ]] && san=("${TSAN[@]}")
      if [[ $role == demo_ub ]]; then
        # Demos are built once per sanitizer they declare (handled below).
        continue
      fi
      local exe="$base.$comp.$mode" log="$base.$comp.$mode.log"
      if ! $cc "${std[@]}" "${STRICT[@]}" "${nowarn_cc[@]}" "${san[@]}" "${extra[@]}" \
              "${srcs[@]}" "${libs[@]}" -o "$exe" >"$log" 2>&1; then
        echo "FAIL build [$comp $mode]: $src"; sed 's/^/    /' "$log" | head -20; fail=1; continue
      fi
      # Learner commands use gcc; Clang names some warnings differently.
      for w in "${expect_warn[@]}"; do
        [[ $comp == gcc ]] || continue
        grep -qE -- "\[$w(=[0-9]*)?\]" "$log" ||
          { echo "FAIL [$comp $mode]: $src says 'Expected warning: $w' but the compiler did not report it"; fail=1; }
      done
      [[ $role == exercise ]] && continue
      local run="$base.$comp.$mode.out" err="$base.$comp.$mode.err" launcher=()
      [[ $mode != plain ]] && launcher=(setarch -R)
      local rc=0
      timeout 120 "${launcher[@]}" "$exe" >"$run" 2>"$err" || rc=$?
      if [[ $rc -ne 0 ]]; then
        echo "FAIL run [$comp $mode] (exit $rc): $src"; cat "$run" "$err" | tail -20 | sed 's/^/    /'
        fail=1; continue
      fi
      if cat "$run" "$err" | grep -qE 'runtime error|Sanitizer|^FAIL'; then
        echo "FAIL output [$comp $mode]: $src"
        cat "$run" "$err" | grep -E 'runtime error|Sanitizer|^FAIL' | head -5 | sed 's/^/    /'
        fail=1
      fi
      if [[ -s "$expected" ]] && ! diff -q <(sed 's/[[:space:]]*$//' "$run") "$expected" >/dev/null; then
        echo "FAIL [$comp $mode]: $src output differs from its 'Expected output' block"
        diff <(sed 's/[[:space:]]*$//' "$run") "$expected" | head -10 | sed 's/^/    /'
        fail=1
      fi
    done
  done

  if [[ $role == demo_ub ]] && ! grep -q 'EMB-EXPECT(' "$all"; then
    # A demo no sanitizer can catch (uninitialised read, unsequenced writes):
    # it must still build on both compilers. Running UB proves nothing.
    for comp in gcc clang; do
      if [[ $lang == cxx ]]; then cc=${comp/gcc/g++}; cc=${cc/clang/clang++}; else cc=$comp; fi
      local -a nowarn_cc=("${nowarn[@]}")
      [[ $comp == clang ]] && nowarn_cc+=("${nowarn_clang[@]}")
      [[ $comp == clang && ${#nowarn_cc[@]} -gt 0 ]] && nowarn_cc+=(-Wno-unknown-warning-option)
      local log="$base.$comp.nosan.log"
      if ! $cc "${std[@]}" "${STRICT[@]}" "${nowarn_cc[@]}" -O0 "${extra[@]}" \
              "${srcs[@]}" "${libs[@]}" -o "$base.$comp.nosan" >"$log" 2>&1; then
        echo "FAIL build [$comp]: $src"; sed 's/^/    /' "$log" | head -20; fail=1
      fi
    done
  fi
  if [[ $role == demo_ub ]]; then
    local line want regex
    while read -r line; do
      want="${line%%)*}"; regex="${line#*): }"
      local -a san=()
      case "$want" in
        asan-ubsan) san=("${ASAN[@]}") ;;
        tsan) san=("${TSAN[@]}") ;;
        *) echo "FAIL: $src has unknown EMB-EXPECT sanitizer '$want'"; fail=1; continue ;;
      esac
      for comp in gcc clang; do
        if [[ $lang == cxx ]]; then cc=${comp/gcc/g++}; cc=${cc/clang/clang++}; else cc=$comp; fi
        local exe="$base.$comp.$want" log="$base.$comp.$want.log"
        local -a nowarn_cc=("${nowarn[@]}")
        [[ $comp == clang ]] && nowarn_cc+=("${nowarn_clang[@]}")
        [[ $comp == clang && ${#nowarn_cc[@]} -gt 0 ]] && nowarn_cc+=(-Wno-unknown-warning-option)
        # -O0, as in the learner's command: the optimiser may delete the very
        # UB a demo shows (Clang removes a malloc/free pair it can see through).
        if ! $cc "${std[@]}" "${STRICT[@]}" "${nowarn_cc[@]}" "${san[@]}" -O0 "${extra[@]}" \
                "${srcs[@]}" "${libs[@]}" -o "$exe" >"$log" 2>&1; then
          echo "FAIL build [$comp $want]: $src"; sed 's/^/    /' "$log" | head -20; fail=1; continue
        fi
        timeout 120 setarch -R "$exe" >"$exe.out" 2>&1
        grep -qE -- "$regex" "$exe.out" ||
          { echo "FAIL [$comp $want]: $src did not report /$regex/"; tail -10 "$exe.out" | sed 's/^/    /'; fail=1; }
      done
    done < <(sed -n 's/.*EMB-EXPECT(\([a-z-]*\)): \(.*\)$/\1): \2/p' "$all" | sed 's/[ ]*\*\/.*$//')
  fi
  return $fail
}
# check_cmake <project dir> <role>: a CMake project (CMake topic). Solutions
# and examples must configure, build and pass their ctest; exercise projects
# (often deliberately incomplete) only need to configure.
check_cmake() {
  local src="$1" role="$2" b
  b="$OUT/$(echo "$src" | tr '/' '_').cmake"
  rm -rf "$b"
  if ! cmake -S "$src" -B "$b" -DCMAKE_BUILD_TYPE=Debug >"$b.log" 2>&1; then
    echo "FAIL cmake configure: $src"; tail -15 "$b.log" | sed 's/^/    /'; return 1
  fi
  [[ $role == exercise ]] && return 0
  if ! cmake --build "$b" >>"$b.log" 2>&1; then
    echo "FAIL cmake build: $src"; tail -15 "$b.log" | sed 's/^/    /'; return 1
  fi
  if ! ctest --test-dir "$b" --no-tests=ignore --output-on-failure >>"$b.log" 2>&1; then
    echo "FAIL ctest: $src"; tail -15 "$b.log" | sed 's/^/    /'; return 1
  fi
  return 0
}

# check_arm <topic>/arm: bare-metal Cortex-M4 code, cross-compiled with the
# same recipe the folder's README gives the learner. The startup file and
# linker script come from 03_memory_deep_dive/01_storage_layout/arm unless
# the folder has its own. Skipped when arm-none-eabi-gcc is not installed.
check_arm() {
  local dir="$1" layout=03_memory_deep_dive/01_storage_layout/arm
  command -v arm-none-eabi-gcc >/dev/null || return 0
  local -a srcs=("$dir"/*.c)
  [[ -f "$dir/startup_cm4.c" ]] || srcs+=("$layout/startup_cm4.c")
  local ld="$layout/cortex_m4.ld"
  [[ -f "$dir/cortex_m4.ld" ]] && ld="$dir/cortex_m4.ld"
  local log="$OUT/$(echo "$dir" | tr '/' '_').arm.log"
  if ! arm-none-eabi-gcc -std=c17 -Wall -Wextra -Wpedantic -Wshadow -Wconversion \
         -Wsign-conversion -Werror -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 \
         -mfloat-abi=hard -Os -g -nostartfiles -T "$ld" "${srcs[@]}" \
         -o "$OUT/$(echo "$dir" | tr '/' '_').elf" >"$log" 2>&1; then
    echo "FAIL build [arm-none-eabi-gcc]: $dir"; sed 's/^/    /' "$log" | head -20; return 1
  fi
}

dispatch() {
  if [[ $2 == arm ]]; then check_arm "$1"
  elif [[ -f "$1/CMakeLists.txt" ]]; then check_cmake "$1" "$2"
  else check_one "$1" "$2"; fi
}
export -f check_one check_cmake check_arm dispatch
export OUT

# Collect (source, role) pairs from the topics.
roots=("$@")
[[ ${#roots[@]} -eq 0 ]] && roots=([0-9][0-9]_*)
list="$OUT/list.txt"
: >"$list"
while IFS= read -r readme; do
  t="$(dirname "$readme")"
  for f in "$t"/examples/*.c "$t"/examples/*.cpp "$t"/examples/*/; do
    [[ -e "$f" ]] || continue
    f="${f%/}"
    case "$(basename "$f")" in demo_ub_*) echo "$f demo_ub" ;; *) echo "$f example" ;; esac
  done >>"$list"
  for f in "$t"/exercises/*/solution.c "$t"/exercises/*/solution.cpp "$t"/exercises/*/solution/; do
    [[ -e "$f" ]] && echo "${f%/} solution"
  done >>"$list"
  for f in "$t"/exercises/*/exercise.c "$t"/exercises/*/exercise.cpp "$t"/exercises/*/exercise/; do
    [[ -e "$f" ]] && echo "${f%/} exercise"
  done >>"$list"
  [[ -d "$t/arm" ]] && echo "$t/arm arm" >>"$list"
done < <(find "${roots[@]}" -path '*/[0-9][0-9]_*/README.md' -mindepth 1 2>/dev/null |
         grep -E '(^|/)[0-9]{2}_[^/]+/[0-9]{2}_[^/]+/README.md$' | sort)

total=$(wc -l <"$list")
if [[ $total -eq 0 ]]; then
  echo "check_code: no topics found under: ${roots[*]}"
  exit 0
fi

# FreeRTOS programs run after the rest, one at a time.
rtos_list="$OUT/rtos.txt" par_list="$OUT/parallel.txt"
: >"$rtos_list"; : >"$par_list"
while read -r f role; do
  srcs_of=("$f")
  [[ -d "$f" ]] && srcs_of=("$f"/*.c)
  if [[ $role != arm ]] && grep -qs '#include "FreeRTOS.h"' "${srcs_of[@]}"; then
    echo "$f $role" >>"$rtos_list"
  else
    echo "$f $role" >>"$par_list"
  fi
done <"$list"
note=""
if [[ -s "$rtos_list" && ! -f "$RTOS/libfreertos.a" ]]; then
  note="NOTE: skipped $(wc -l <"$rtos_list") FreeRTOS files: run tools/fetch_freertos.sh first"
  total=$((total - $(wc -l <"$rtos_list")))
  : >"$rtos_list"
fi

report="$OUT/report.txt"
xargs -r -P "$(nproc)" -L 1 bash -c 'dispatch "$0" "$1"' <"$par_list" >"$report" 2>&1
xargs -r -P 1 -L 1 bash -c 'dispatch "$0" "$1"' <"$rtos_list" >>"$report" 2>&1
[[ -n "$note" ]] && echo "$note"

if [[ -s "$report" ]]; then
  cat "$report"
  echo "check_code: FAILED ($(grep -c '^FAIL' "$report") problems in $total files)"
  exit 1
fi
echo "check_code: OK ($total files)"
