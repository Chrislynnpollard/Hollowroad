"""Host gate for focused-only progression and cosmetic roster visitors."""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT=Path(__file__).resolve().parents[1]

class RosterVisitorsTest(unittest.TestCase):
    def test_runtime(self):
        with tempfile.TemporaryDirectory(prefix='roster-visitors-') as directory:
            for name in ('roster_visitors','live_world_runtime'):
                binary=Path(directory)/name
                subprocess.run(['g++','-std=c++17','-O0','-DCARDPUTER_HOLLOWROAD',
                                str(ROOT/f'tests/test_{name}.cpp'),'-o',str(binary)],check=True)
                subprocess.run([str(binary)],check=True)

if __name__=='__main__':unittest.main()
