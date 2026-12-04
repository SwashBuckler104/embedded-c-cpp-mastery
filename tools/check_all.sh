#!/usr/bin/env bash
# Everything CI checks, in one command (maintainers only; learners never need it).
#
#   tools/check_all.sh
#
# 1. tools/check_repo.sh       forbidden words, em dashes, relative Markdown links
# 2. tools/fetch_freertos.sh   only if the FreeRTOS library has not been built yet
# 3. tools/check_code.sh       every example, solution and exercise stub: GCC and
#                              Clang, plain and sanitized, Expected output diffs,
#                              UB demos, arm/ cross-builds when arm-none-eabi-gcc
#                              is installed
#
# Needs gcc, g++, clang, clang++, git and python3. On Ubuntu 22.04 install the
# `clang` package for the clang/clang++ names.
set -uo pipefail
cd "$(dirname "$0")/.."

fail=0
step() { printf '\n=== %s\n' "$*"; }

step "repository hygiene"
tools/check_repo.sh || fail=1

if [[ ! -f 04_concurrency_and_rtos/freertos/build/libfreertos.a ]]; then
  step "FreeRTOS library"
  tools/fetch_freertos.sh || fail=1
fi

step "code"
tools/check_code.sh || fail=1

if [[ $fail -eq 0 ]]; then
  printf '\nALL CHECKS PASSED\n'
else
  printf '\nSOME CHECKS FAILED\n'
fi
exit $fail
