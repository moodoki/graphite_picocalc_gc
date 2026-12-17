#!/usr/bin/env python3
"""Fail if a hand-written version string disagrees with CMakeLists.txt.

The homepage badge said v0.4.0 for two releases, because nothing tied it to
the version the firmware is built as. This checks every place a person has to
remember to bump, against the one the build uses.

Usage: python3 scripts/check-release-version.py
"""

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

# (file, pattern whose group 1 must equal the CMake version)
PLACES = [
    ("homepage/index.html", r'<span class="badge">v(\d+\.\d+\.\d+)</span>'),
    ("README.md", r"\*\*\[Download v(\d+\.\d+\.\d+)\]"),
    ("ROADMAP.md", r"Current release: \*\*\[v(\d+\.\d+\.\d+)\]"),
]


def main() -> int:
    cmake = (ROOT / "CMakeLists.txt").read_text()
    m = re.search(r"^\s*VERSION\s+(\d+\.\d+\.\d+)\s*$", cmake, re.M)
    if not m:
        print("check-release-version: no VERSION in CMakeLists.txt", file=sys.stderr)
        return 1
    want = m.group(1)

    bad = 0
    for rel, pattern in PLACES:
        found = re.findall(pattern, (ROOT / rel).read_text())
        if found != [want]:
            shown = ", ".join(found) if found else "nothing"
            print(f"check-release-version: {rel} has {shown}, CMakeLists.txt has {want}",
                  file=sys.stderr)
            bad += 1
    if bad:
        return 1
    print(f"check-release-version: {len(PLACES)} places match v{want}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
