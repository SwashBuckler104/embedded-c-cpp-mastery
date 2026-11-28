#!/usr/bin/env python3
"""Check that relative links in tracked Markdown files resolve to real paths.

External links (http, https, mailto) and pure #anchors are skipped.
Exit code 1 if any link is broken.
"""
import pathlib
import re
import subprocess
import sys

LINK = re.compile(r"(?<!!)\[[^\]]*\]\(([^)\s]+)(?:\s+\"[^\"]*\")?\)")


def tracked_markdown(root: pathlib.Path):
    out = subprocess.run(
        ["git", "ls-files", "--cached", "--others", "--exclude-standard", "*.md"],
        cwd=root, capture_output=True, text=True, check=True).stdout
    return [root / p for p in out.split()]


def main() -> int:
    root = pathlib.Path(__file__).resolve().parent.parent
    broken = []
    for md in tracked_markdown(root):
        if not md.exists():
            continue
        text = md.read_text(encoding="utf-8")
        # Ignore links inside fenced code blocks.
        text = re.sub(r"```.*?```", "", text, flags=re.S)
        for target in LINK.findall(text):
            if re.match(r"^(https?:|mailto:|#)", target):
                continue
            path = target.split("#", 1)[0]
            if not path:
                continue
            if not (md.parent / path).exists():
                broken.append(f"{md.relative_to(root)}: {target}")
    if broken:
        print("FAIL: broken relative links:")
        print("\n".join("  " + b for b in broken))
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
