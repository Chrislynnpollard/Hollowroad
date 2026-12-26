#!/usr/bin/env python3
"""Exercise the real game implementation on both host and Cardputer paths."""
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory(prefix="quarry-armor-runtime-") as directory:
    folder = Path(directory)
    for target, flags in (("simulator", []), ("cardputer", ["-DCARDPUTER_HOLLOWROAD"])):
        binary = folder / target
        subprocess.run(["g++", "-std=c++17", "-O2", *flags,
                        str(ROOT / "tests/test_quarry_armor_runtime.cpp"), "-o", str(binary)], check=True)
        subprocess.run([str(binary), str(folder / (target + "-output"))], check=True)
