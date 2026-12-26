#!/usr/bin/env python3
"""Normalize the generated Starwoven atlas to locked palette/attachment masks.

No art is drawn here. Generated cells are fitted to the existing garment bounds;
the established alpha mask protects hero skin, hands, and neighboring slots.
"""
import json
from pathlib import Path
from PIL import Image

PACK=Path(__file__).resolve().parents[1]/'assets/woodland'

def main():
    manifest=json.loads((PACK/'assets.json').read_text())
    index=json.loads((PACK/'rgb565/index.json').read_text())
    palette=[tuple(bytes.fromhex(c[1:])) for c in json.loads((PACK/'palette.json').read_text())['colors']]
    source=Image.open(PACK/'source/starwoven/generated.png').convert('RGBA')
    layout=json.loads((PACK/'source/starwoven/layout.json').read_text())
    targets=['starwoven_hood','starwoven_robes','starwoven_leggings']
    for row,names in enumerate(layout):
        for col,base in enumerate(names):
            target=('item_'+targets[row] if col==0 else
                    'equip_'+targets[row]+'_'+base.split('_')[-2]+'_'+base.split('_')[-1])
            record=index['assets'][base]
            original=Image.open(PACK/manifest['assets'][base]['file']).convert('RGBA')
            bounds=original.getchannel('A').getbbox()
            cell=source.crop((round(col*source.width/9),round(row*source.height/3),
                              round((col+1)*source.width/9),round((row+1)*source.height/3)))
            mask=cell.getchannel('A').point(lambda a:255 if a>=128 else 0)
            assert mask.getbbox(),target
            fitted=cell.crop(mask.getbbox()).resize((bounds[2]-bounds[0],bounds[3]-bounds[1]),Image.Resampling.NEAREST)
            canvas=Image.new('RGBA',original.size)
            canvas.paste(fitted,bounds[:2])
            data=bytearray()
            for pixel,old in zip(canvas.getdata(),original.getdata()):
                if not old[3]:data.append(0);continue
                data.append(min(range(1,len(palette)),key=lambda i:sum((palette[i][c]-pixel[c])**2 for c in range(3))))
            output=Image.new('RGBA',original.size)
            output.putdata([palette[c]+(255 if c else 0,) for c in data])
            output.save(PACK/f'sprites/{target}.png')
            (PACK/f'rgb565/{target}.idx8').write_bytes(data)
            manifest['assets'][target]={**manifest['assets'][base],'file':f'sprites/{target}.png'}
            index['assets'][target]={**record,'file':f'{target}.idx8'}
    (PACK/'assets.json').write_text(json.dumps(manifest,indent=2)+'\n')
    (PACK/'rgb565/index.json').write_text(json.dumps(index,indent=2)+'\n')

if __name__=='__main__':main()
