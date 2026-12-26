#!/usr/bin/env python3
"""Validate new weapon content and both shared gameplay host profiles."""
import json
from pathlib import Path
import subprocess
import tempfile
from PIL import Image
ROOT=Path(__file__).resolve().parents[1]
PACK=ROOT/'assets/woodland'
rows=json.loads((PACK/'weapon_progression.json').read_text())
items=json.loads((PACK/'item_definitions.json').read_text())
manifest=json.loads((PACK/'assets.json').read_text())['assets']
index=json.loads((PACK/'rgb565/index.json').read_text())['assets']
grips=json.loads((PACK/'equipment_attachments.json').read_text())['grips']
palette=[tuple(bytes.fromhex(c[1:])) for c in json.loads((PACK/'palette.json').read_text())['colors']]
gear=(ROOT/'src/equipment_catalog.h').read_text();unique=set()
assert len(rows)==9
for slot in ['SWORD','BOW','STAFF']:
    assert sorted(x['level'] for x in rows if x['slot']==slot)==[10,35,70]
for row in rows:
    expected='{ITEM_%(name)s,GEAR_%(slot)s,%(code)d,%(power)d,0,%(ranged)d,%(magic)d,%(delay)d,WEAPON_STANDARD,%(level)d}'%row
    assert expected in gear,row['name']
    assert items[row['name']]['buy']==row['price']
    name='equip_'+row['name'].lower();data=(PACK/'rgb565'/index[name]['file']).read_bytes()
    assert len(data)==256 and max(data)<64 and data not in unique;unique.add(data)
    gx,gy=grips[name];assert data[gy*16+gx]
    assert manifest[name]['size']==[16,16] and manifest[name]['pivot']==[8,14]
    assert list(Image.open(PACK/manifest[name]['file']).convert('RGBA').getdata())==[palette[c]+(255 if c else 0,) for c in data]
with tempfile.TemporaryDirectory(prefix='hr-weapon-test-') as directory:
    for name,flags in [('desktop',[]),('cardputer',['-DCARDPUTER_HOLLOWROAD'])]:
        binary=Path(directory)/name
        subprocess.run(['g++','-std=c++17','-O1',*flags,str(ROOT/'tests/test_weapon_progression.cpp'),'-o',str(binary)],check=True)
        subprocess.run([str(binary)],check=True)
