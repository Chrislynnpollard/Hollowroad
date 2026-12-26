"""Exercise shared multi-attacker targeting and retreat decisions."""
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory(prefix="hr-multi-combat-") as directory:
    binary = str(Path(directory) / "multi_combat")
    subprocess.run(["g++", "-std=c++17", "-O0", "-DCARDPUTER_HOLLOWROAD",
                    str(ROOT / "tests/test_multi_combat.cpp"), "-o", binary], check=True)
    subprocess.run([binary], check=True)
