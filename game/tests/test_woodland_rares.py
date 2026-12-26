#!/usr/bin/env python3
import json
from pathlib import Path
import subprocess
import tempfile
from PIL import Image
ROOT=Path(__file__).resolve().parents[1];PACK=ROOT/'assets/woodland'
rows=json.loads((PACK/'woodland_rare_equipment.json').read_text());assert len(rows['weapons'])==len(rows['armor'])==9
manifest=json.loads((PACK/'assets.json').read_text())['assets'];index=json.loads((PACK/'rgb565/index.json').read_text())['assets'];drops=json.loads((PACK/'drop_tables.json').read_text())
layout=json.loads((PACK/'source/woodland_rares/armor_layout.json').read_text());unique=set()
for row in rows['weapons']+rows['armor']:
    matches=[entry for table in drops.values() for entry in table if entry['item']==row['name']]
    assert matches==[dict(item=row['name'],chance=1,minimum=1,maximum=1)]
    assert matches[0] in drops[row['drop']]
    icon=('equip_' if row in rows['weapons'] else 'item_')+row['name'].lower()
    data=(PACK/'rgb565'/index[icon]['file']).read_bytes();assert data not in unique;unique.add(data);assert max(data)<64
for i,row in enumerate(rows['armor']):
    for col,base in enumerate(layout[i%3]):
        name=('item_' if col==0 else 'equip_')+row['name'].lower()+('' if col==0 else '_'+'_'.join(base.split('_')[-2:]))
        old=(PACK/'rgb565'/index[base]['file']).read_bytes();new=(PACK/'rgb565'/index[name]['file']).read_bytes()
        assert list(map(bool,old))==list(map(bool,new)) and manifest[name]['pivot']==manifest[base]['pivot']
        assert old!=new
with tempfile.TemporaryDirectory(prefix='hr-rare-tests-') as directory:
    for name,flags in [('desktop',[]),('cardputer',['-DCARDPUTER_HOLLOWROAD'])]:
        binary=Path(directory)/name
        subprocess.run(['g++','-std=c++17','-O1',*flags,str(ROOT/'tests/test_woodland_rares.cpp'),'-o',str(binary)],check=True)
        subprocess.run([str(binary)],check=True)
