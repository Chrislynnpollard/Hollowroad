#!/usr/bin/env python3
"""Export the woodland crafting station from its native source art."""
import json
from pathlib import Path
from PIL import Image
ROOT=Path(__file__).resolve().parents[1]
PACK=ROOT/'assets'/'woodland'
name='crafting_station'
source=Image.open(PACK/'source'/'crafting_station_source.png').convert('RGBA')
manifest=json.loads((PACK/'assets.json').read_text())
index=json.loads((PACK/'rgb565'/'index.json').read_text())
palette=[tuple(bytes.fromhex(c[1:])) for c in json.loads((PACK/'palette.json').read_text())['colors']]
ids=[]
for r,g,b,a in source.getdata():
    ids.append(0 if a < 72 else min(range(1,64),key=lambda i:sum((v-q)**2 for v,q in zip((r,g,b),palette[i]))))
native=Image.new('RGBA',source.size)
native.putdata([palette[i]+(255 if i else 0,) for i in ids])
native.save(PACK/'sprites'/f'{name}.png')
(PACK/'rgb565'/f'{name}.idx8').write_bytes(bytes(ids))
manifest['assets'][name]={'file':f'sprites/{name}.png','size':[32,32],'pivot':[16,29],'kind':'prop','sort_mode':'foot_y'}
index['assets'][name]={'file':f'{name}.idx8','width':32,'height':32,'bytes':len(ids)}
(PACK/'assets.json').write_text(json.dumps(manifest,indent=2)+'\n')
(PACK/'rgb565'/'index.json').write_text(json.dumps(index,indent=2)+'\n')
preview=native.resize((256,256),Image.Resampling.NEAREST)
preview.save(PACK/'previews'/'crafting_station_8x.png')
print('Exported crafting station asset.')
