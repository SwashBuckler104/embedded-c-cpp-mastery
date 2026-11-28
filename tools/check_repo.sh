#!/usr/bin/env bash
# Repository hygiene checks (also run in CI):
#   1. no references to another language's runtime that this course used to be
#      framed around (the pattern is written with [] so it doesn't match itself)
#   2. no em dash characters (house style: use a plain "-")
#   3. every relative Markdown link points at an existing file
set -uo pipefail
cd "$(dirname "$0")/.."
fail=0

if git grep --untracked -niI -e 'jav[a]' -e 'jv[m]' -- . ':!*.pdf' >/dev/null 2>&1; then
  echo "FAIL: forbidden language references found:"
  git grep --untracked -niI -e 'jav[a]' -e 'jv[m]' -- .
  fail=1
fi

if git grep --untracked -nI $'\xe2\x80\x94' -- . >/dev/null 2>&1; then
  echo "FAIL: em dash found (use '-'):"
  git grep --untracked -nI $'\xe2\x80\x94' -- .
  fail=1
fi

python3 tools/check_links.py || fail=1

if [[ $fail -eq 0 ]]; then
  echo "repository hygiene: OK"
fi
exit $fail
