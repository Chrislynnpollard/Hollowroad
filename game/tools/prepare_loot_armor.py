#!/usr/bin/env python3
"""Derive loot armor from the game's existing indexed garment overlays.

Palette mappings and small stitched accents are authored here; silhouettes,
attachment pivots and directional poses stay aligned with the existing hero.
"""
import json
from pathlib import Path
from PIL import Image

PACK = Path(__file__).resolve().parents[1] / 'assets/woodland'
VARIANTS = (
    ('scavenger_vest', 'leather_jacket', (1.20, .87, .70)),
    ('trailwarden_leggings', 'leather_pants', (.72, 1.05, .78)),
    ('runekeeper_vestments', 'cloth_chest_3', (.80, .93, 1.23)),
)

def main():
    manifest = json.loads((PACK/'assets.json').read_text())
    index = json.loads((PACK/'rgb565/index.json').read_text())
    palette = [tuple(bytes.fromhex(c[1:])) for c in json.loads((PACK/'palette.json').read_text())['colors']]
    def nearest(color):
        return min(range(1, len(palette)), key=lambda i: sum((a-b)**2 for a,b in zip(palette[i], color)))
    for name, base, tint in VARIANTS:
        pairs = [(f'item_{name}', base)]
        pairs += [(f'equip_{name}_{d}_{p}', f'equip_{base}_{d}_{p}')
                  for d in ('north','east','south','west') for p in ('idle','action')]
        for target, source in pairs:
            record = index['assets'][source]
            original = (PACK/'rgb565'/record['file']).read_bytes()
            colors = {0:0}
            for color in set(original)-{0}:
                colors[color] = nearest(tuple(min(255, round(v*t)) for v,t in zip(palette[color], tint)))
            data = bytearray(colors[c] for c in original)
            width, height = record['width'], record['height']
            # Stitch/fastener detail only touches opaque garment pixels.
            accent = nearest((178,143,94) if name=='scavenger_vest' else
                             (158,177,105) if name=='trailwarden_leggings' else (111,211,206))
            for y in range(height):
                for x in range(width):
                    i=y*width+x
                    if data[i] and ((x==width//2 and y%4==1) if name!='trailwarden_leggings'
                                    else (y==height*3//4 and x%3==0)):
                        data[i]=accent
            im=Image.new('RGBA',(width,height))
            im.putdata([palette[c]+(255 if c else 0,) for c in data])
            im.save(PACK/f'sprites/{target}.png')
            (PACK/f'rgb565/{target}.idx8').write_bytes(data)
            manifest['assets'][target]={**manifest['assets'][source], 'file':f'sprites/{target}.png'}
            index['assets'][target]={**record, 'file':f'{target}.idx8'}
    (PACK/'assets.json').write_text(json.dumps(manifest,indent=2)+'\n')
    (PACK/'rgb565/index.json').write_text(json.dumps(index,indent=2)+'\n')

if __name__=='__main__': main()
