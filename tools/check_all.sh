#!/usr/bin/env bash
# Build and test everything the way CI does, locally.
#
#   tools/check_all.sh            # GCC + Clang: debug, asan-ubsan, tsan
#   tools/check_all.sh quick      # GCC debug + asan-ubsan only
#   WITH_FREERTOS=1 tools/check_all.sh   # also the FreeRTOS presets
#
# Clang presets call `clang`/`clang++`. On Ubuntu 22.04 install the `clang`
# package.
set -euo pipefail
cd "$(dirname "$0")/.."

mode="${1:-full}"
jobs="$(nproc)"
fail=0

step() { printf '\n=== %s\n' "$*"; }

# The sanitizer a preset must produce, from its name.
expected_sanitizer() {
  case "$1" in
    *asan-ubsan) echo asan-ubsan ;;
    *tsan) echo tsan ;;
    *) echo "" ;;
  esac
}

# Configure a preset and make sure the cache really carries the preset's
# sanitizer. When the compiler path changes, CMake deletes the cache and
# re-runs without the preset's cache variables, silently producing an
# unsanitized build; wipe and reconfigure in that case.
configure_preset() {
  local p="$1" want got
  cmake --preset "$p" >/dev/null
  want="$(expected_sanitizer "$p")"
  got="$(sed -n 's/^EMB_SANITIZER:STRING=//p' "build/$p/CMakeCache.txt")"
  if [[ "$got" != "$want" ]]; then
    echo "build/$p has EMB_SANITIZER='$got', expected '$want': reconfiguring from scratch" >&2
    rm -rf "build/$p"
    cmake --preset "$p" >/dev/null
    got="$(sed -n 's/^EMB_SANITIZER:STRING=//p' "build/$p/CMakeCache.txt")"
    if [[ "$got" != "$want" ]]; then
      echo "build/$p still has EMB_SANITIZER='$got'" >&2
      return 1
    fi
  fi
}

run_preset() {
  local p="$1" labels="$2"
  step "configure + build: $p"
  configure_preset "$p"
  cmake --build --preset "$p" -j "$jobs"
  step "test: $p (labels: $labels)"
  if ! ctest --preset "$p" -L "$labels" -j "$jobs"; then
    fail=1
  fi
}

step "repository hygiene"
tools/check_repo.sh || fail=1

step "plain-program topics (tools/check_code.sh)"
tools/check_code.sh || fail=1

run_preset debug 'example|solution'
run_preset asan-ubsan 'example|solution|demo_ub'
if [[ "$mode" != quick ]]; then
  run_preset tsan 'tsan|demo_ub'
  if command -v clang >/dev/null; then
    run_preset clang-debug 'example|solution'
    run_preset clang-asan-ubsan 'example|solution|demo_ub'
    run_preset clang-tsan 'tsan|demo_ub'
  else
    echo "clang not on PATH: skipping Clang presets" >&2
    fail=1
  fi
fi
if [[ "${WITH_FREERTOS:-0}" == 1 ]]; then
  run_preset freertos 'example|solution'
  run_preset freertos-asan-ubsan 'example|solution'
fi

# Exercise stubs must compile (their tests are expected to fail).
step "exercise stubs compiled in every preset above (build would have failed otherwise)"

if [[ $fail -ne 0 ]]; then
  echo "SOME CHECKS FAILED" >&2
  exit 1
fi
echo "ALL CHECKS PASSED"
