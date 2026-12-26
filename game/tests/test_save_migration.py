#!/usr/bin/env python3
"""Rapid-dev policy: validate current saves and reject incompatible old formats.

The former migration suite is intentionally replaced: compatibility was waived
by the user. Keep this entry point for existing test runners.
"""
from pathlib import Path
import subprocess
import tempfile
ROOT=Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory(prefix='hr-save-tests-') as directory:
    for name,flags in [('desktop',[]),('cardputer',['-DCARDPUTER_HOLLOWROAD'])]:
        binary=Path(directory)/name
        subprocess.run(['g++','-std=c++17','-O1',*flags,str(ROOT/'tests/test_save_integrity.cpp'),'-o',str(binary)],check=True)
        subprocess.run([str(binary)],check=True)
