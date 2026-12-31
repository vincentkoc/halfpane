#!/usr/bin/env python3
"""Checks or sets the version in every package.

  version.py          print the version, or fail if the packages disagree
  version.py v0.2.0   also fail unless it is this one
  version.py --set 0.2.0
"""
import re
import sys
from pathlib import Path

root = Path(__file__).resolve().parent.parent
NUMBER = r"\d+\.\d+\.\d+(?:-[0-9A-Za-z.]+)?"
PLACES = {
    "src/Halfpane.h": rf'(#define HP_VERSION ")({NUMBER})(")',
    "Cargo.toml": rf'(name = "halfpane"\nversion = ")({NUMBER})(")',
    "Cargo.lock": rf'(name = "halfpane"\nversion = ")({NUMBER})(")',
    "library.json": rf'("version": ")({NUMBER})(")',
    "library.properties": rf"(\nversion=)({NUMBER})(\n)",
    "idf_component.yml": rf'(version: ")({NUMBER})(")',
}


def find(path, pattern):
    match = re.search(pattern, (root / path).read_text())
    if not match:
        sys.exit(f"{path}: no version found")
    return match[2]


args = sys.argv[1:]
if args[:1] == ["--set"]:
    if len(args) != 2 or not re.fullmatch(NUMBER, args[1]):
        sys.exit("usage: version.py --set 0.2.0")
    for path, pattern in PLACES.items():
        find(path, pattern)
        text = (root / path).read_text()
        (root / path).write_text(re.sub(pattern, lambda m: m[1] + args[1] + m[3], text, count=1))
versions = {path: find(path, pattern) for path, pattern in PLACES.items()}
if len(set(versions.values())) != 1:
    sys.exit("The packages disagree:\n" + "\n".join(f"  {v}  {p}" for p, v in versions.items()))
version = next(iter(versions.values()))
if args and args[0] != "--set" and args[0].removeprefix("v") != version:
    sys.exit(f"The packages say {version}, not {args[0]}")
print(version)
