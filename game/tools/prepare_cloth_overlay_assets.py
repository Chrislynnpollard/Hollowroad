#!/usr/bin/env python3
"""Build pose-matched cloth armor overlays from the generated base hero silhouettes."""
import json
from pathlib import Path
from PIL import Image
ROOT=Path(__file__).resolve().parents[1]; PACK=ROOT/'assets'/'woodland'
manifest=json.loads((PACK/'assets.json').read_text()); index=json.loads((PACK/'rgb565'/'index.json').read_text())
palette=[tuple(bytes.fromhex(c[1:])) for c in json.loads((PACK/'palette.json').read_text())['colors']]
directions=('north','east','south','west'); states=('idle','action')
source=Image.open(PACK/'source'/'cloth_armor_overlays_source.png').convert('RGBA')
preview=Image.new('RGBA',(8*32,6*32),(24,28,28,255))
for row,slot in enumerate(('chest','pants')):
 for tier in range(1,4):
  for d,direction in enumerate(directions):
   for s,state in enumerate(states):
    column=d*2+s; sy=(row*3+tier-1)*32; sx=column*32
    native=source.crop((sx,sy,sx+32,sy+32))
    name=f'equip_cloth_{slot}_{tier}_{direction}_{state}'
    ids=[]
    for r,g,b,a in native.getdata(): ids.append(0 if a<72 else min(range(1,64),key=lambda i:sum((v-q)**2 for v,q in zip((r,g,b),palette[i]))))
    locked=Image.new('RGBA',(32,32)); locked.putdata([palette[i]+(255 if i else 0,) for i in ids])
    locked.save(PACK/'sprites'/f'{name}.png'); (PACK/'rgb565'/f'{name}.idx8').write_bytes(bytes(ids))
    manifest['assets'][name]={'file':f'sprites/{name}.png','size':[32,32],'pivot':[16,30],'kind':'equipment_overlay','slot':slot,'tier':tier,'direction':direction,'state':state}
    index['assets'][name]={'file':f'{name}.idx8','width':32,'height':32,'bytes':len(ids)}
    base=Image.open(PACK/'sprites'/f'hero_base_{direction}_{state}.png').convert('RGBA')
    preview.alpha_composite(base,(sx,sy)); preview.alpha_composite(locked,(sx,sy))
preview.resize((1024,768),Image.Resampling.NEAREST).save(PACK/'previews'/'cloth_armor_overlays_4x.png')
(PACK/'assets.json').write_text(json.dumps(manifest,indent=2)+'\n'); (PACK/'rgb565'/'index.json').write_text(json.dumps(index,indent=2)+'\n')
print('Exported 48 pose-matched cloth armor overlays.')
