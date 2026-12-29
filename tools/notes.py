#!/usr/bin/env python3
"""Prints one version's part of CHANGELOG.md: notes.py v0.1.0"""
import re
import sys
from pathlib import Path

version = sys.argv[1].removeprefix("v")
text = (Path(__file__).resolve().parent.parent / "CHANGELOG.md").read_text()
match = re.search(rf"^## {re.escape(version)}\b.*?\n(.*?)(?=^## |\Z)", text, re.M | re.S)
if not match or not match[1].strip():
    sys.exit(f"CHANGELOG.md has nothing for {version}")
print(match[1].strip())
