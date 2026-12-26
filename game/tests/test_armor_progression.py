#!/usr/bin/env python3
"""Check the progression catalog and real runtime in both hardware profiles."""
import json
from pathlib import Path
import subprocess
import tempfile

ROOT=Path(__file__).resolve().parents[1]
rows=json.loads((ROOT/'assets/woodland/armor_progression.json').read_text())
gear=(ROOT/'src/equipment_catalog.h').read_text()
assert len(rows)==18
assert sorted({r['level'] for r in rows})==[1,10,20,35,50,70]
items=json.loads((ROOT/'assets/woodland/item_definitions.json').read_text())
for row in rows:
    expected='{ITEM_%(name)s,GEAR_%(slot)s,%(code)d,0,%(armor)d,%(ranged)d,%(magic)d,0,WEAPON_STANDARD,%(level)d}'%row
    assert expected in gear,row['name']
    assert items[row['name']]['buy']==row['price']
for level in {r['level'] for r in rows}:
    assert {r['slot'] for r in rows if r['level']==level}=={'HEAD','CHEST','LEGS'}
with tempfile.TemporaryDirectory(prefix='hr-armor-test-') as directory:
    for name,flags in [('desktop',[]),('cardputer',['-DCARDPUTER_HOLLOWROAD'])]:
        binary=Path(directory)/name
        subprocess.run(['g++','-std=c++17','-O1',*flags,str(ROOT/'tests/test_armor_progression.cpp'),'-o',str(binary)],check=True)
        subprocess.run([str(binary)],check=True)
