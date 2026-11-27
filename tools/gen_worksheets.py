#!/usr/bin/env python3
"""Generate worksheet/ files from src/ reference files.

Every reference file marks the part you should write yourself with:

    // >>> SOLUTION: <hint>
    ... reference code ...
    // <<< SOLUTION

This script copies NN_module/src/**.cpp to NN_module/worksheet/**.cpp and replaces
each marked block with `// TODO: <hint>`. Build worksheets with
`cmake -B build -DBUILD_WORKSHEETS=ON` and run `ctest -R worksheet` — a test
passes once your implementation is correct.

Usage:  python3 tools/gen_worksheets.py          (regenerate all, overwrites worksheets!)
        python3 tools/gen_worksheets.py --check  (exit 1 if worksheets are out of date)
"""
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
BLOCK = re.compile(
    r"^(?P<indent>[ \t]*)// >>> SOLUTION:(?P<hint>.*?)\n(?P<body>.*?)^[ \t]*// <<< SOLUTION[^\n]*\n",
    re.S | re.M,
)
HEADER = (
    "// WORKSHEET — generated from ../src by tools/gen_worksheets.py.\n"
    "// Replace every `// TODO:` with your own code, then run:\n"
    "//   cmake -B build -DBUILD_WORKSHEETS=ON && cmake --build build -- -k && ctest --test-dir build -R worksheet\n"
    "// Compare with the reference solution in src/ only after you've tried.\n\n"
)


def convert(text: str) -> str:
    def repl(m: re.Match) -> str:
        indent, hint = m.group("indent"), m.group("hint").strip()
        # Continuation lines of a multi-line hint are kept as comments by the regex body;
        # pull any leading "//" comment lines from the body into the TODO.
        extra = []
        for line in m.group("body").splitlines():
            s = line.strip()
            if s.startswith("//"):
                extra.append(s[2:].strip())
            else:
                break
        lines = [f"{indent}// TODO: {hint}"] + [f"{indent}//       {e}" for e in extra]
        return "\n".join(lines) + "\n"

    return HEADER + BLOCK.sub(repl, text)


def main() -> int:
    check = "--check" in sys.argv
    stale = []
    for src in sorted(ROOT.glob("[0-9][0-9]_*/src/**/*.cpp")):
        rel = src.relative_to(ROOT / src.parts[len(ROOT.parts)] / "src")
        dst = ROOT / src.parts[len(ROOT.parts)] / "worksheet" / rel
        out = convert(src.read_text())
        if check:
            if not dst.exists() or dst.read_text() != out:
                stale.append(str(dst.relative_to(ROOT)))
            continue
        dst.parent.mkdir(parents=True, exist_ok=True)
        dst.write_text(out)
        print(f"wrote {dst.relative_to(ROOT)}")
    if check and stale:
        print("worksheets out of date:\n  " + "\n  ".join(stale))
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
