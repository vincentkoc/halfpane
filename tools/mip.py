#!/usr/bin/env python3
"""Lays out the MicroPython files for a release: mip.py MODULES OUT TAG

MODULES holds one folder for each processor with its _halfpane.mpy inside.
"""
import json
import shutil
import sys
from pathlib import Path

root = Path(__file__).resolve().parent.parent
modules, out, tag = Path(sys.argv[1]), Path(sys.argv[2]), sys.argv[3]
home = f"https://github.com/vincentkoc/halfpane/releases/download/{tag}"
shared = ["halfpane.py", "halfpane_art.py", "halfpane_certs.py", "halfpane_icons.py"]
out.mkdir(parents=True, exist_ok=True)
for name in shared:
    shutil.copy(root / "mpy" / name, out / name)
found = sorted(modules.glob("*/_halfpane.mpy"))
if not found:
    sys.exit(f"No modules in {modules}")
for module in found:
    arch = module.parent.name
    shutil.copy(module, out / f"halfpane-{arch}.mpy")
    urls = [[name, f"{home}/{name}"] for name in shared] + [["_halfpane.mpy", f"{home}/halfpane-{arch}.mpy"]]
    (out / f"micropython-{arch}.json").write_text(json.dumps({"version": tag.removeprefix("v"), "urls": urls}, indent=2) + "\n")
    print(arch, module.stat().st_size)
