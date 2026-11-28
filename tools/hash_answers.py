#!/usr/bin/env python3
"""Print the FNV-1a hashes that quiz tests use to check answer files.

Usage: tools/hash_answers.py path/to/solution.txt

Each meaningful line (not blank, not starting with '#') is trimmed,
lower-cased and has inner whitespace collapsed, exactly like
emb_check_answer_hashes() in common/test/emb_test_main.c. Paste the output
into the quiz's test.c.
"""
import sys


def fnv1a(text: str) -> int:
    h = 2166136261
    for byte in text.encode():
        h ^= byte
        h = (h * 16777619) & 0xFFFFFFFF
    return h


def normalise(line: str) -> str:
    return " ".join(line.split()).lower()


def main() -> int:
    if len(sys.argv) != 2:
        print(__doc__)
        return 2
    with open(sys.argv[1], encoding="utf-8") as f:
        lines = [normalise(l) for l in f if l.strip() and not l.strip().startswith("#")]
    print("static const uint32_t kAnswerHashes[] = {")
    for line in lines:
        print(f"    0x{fnv1a(line):08X}u,")
    print("};")
    return 0


if __name__ == "__main__":
    sys.exit(main())
