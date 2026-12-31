#!/usr/bin/env python3
"""Writes keywords.txt, which the Arduino IDE uses to color names."""
import re
from pathlib import Path

root = Path(__file__).resolve().parent.parent
text = "".join((root / "src" / name).read_text() for name in ("Halfpane.h", "halfpane_art.h", "halfpane_icons.h", "halfpane_smooth.h"))
calls = set(re.findall(r"\b(hp_[a-z0-9_]+)\(", text))
types = set(re.findall(r"^\} (hp_[a-z0-9_]+);", text, re.M)) | set(re.findall(r"^typedef struct (hp_[a-z0-9_]+)", text, re.M))
constants = set(re.findall(r"\b(HP_[A-Z0-9_]+)\b", text))
rows = [f"{n}\tKEYWORD1" for n in sorted(types)] + [f"{n}\tKEYWORD2" for n in sorted(calls - types)] + [f"{n}\tLITERAL1" for n in sorted(constants)]
(root / "keywords.txt").write_text("\n".join(rows) + "\n")
