#!/usr/bin/env python3
"""Normalize generated weapon cells to compact 16x16 indexed equipment sprites.

The single held sprite doubles as the inventory icon; mirrored hand attachments
reuse existing rendering. Source art and exact generation prompt are retained.
"""
import json
from pathlib import Path
from PIL import Image
PACK=Path(__file__).resolve().parents[1]/'assets/woodland'

def main():
    manifest=json.loads((PACK/'assets.json').read_text())
    index=json.loads((PACK/'rgb565/index.json').read_text())
    attachments=json.loads((PACK/'equipment_attachments.json').read_text())
    palette=[tuple(bytes.fromhex(c[1:])) for c in json.loads((PACK/'palette.json').read_text())['colors']]
    rows=json.loads((PACK/'weapon_progression.json').read_text())
    bases=json.loads((PACK/'source/weapon_batch/layout.json').read_text())
    source=Image.open(PACK/'source/weapon_batch/generated.png').convert('RGBA')
    for i,row in enumerate(rows):
        y,x=divmod(i,3);base=bases[y][x];name='equip_'+row['name'].lower()
        cell=source.crop((round(x*source.width/3),round(y*source.height/3),round((x+1)*source.width/3),round((y+1)*source.height/3)))
        mask=cell.getchannel('A').point(lambda a:255 if a>=128 else 0)
        bounds=mask.getbbox();assert bounds,name
        old=Image.open(PACK/manifest['assets'][base]['file']).convert('RGBA')
        target=old.getchannel('A').getbbox()
        cell=cell.crop(bounds).resize((target[2]-target[0],target[3]-target[1]),Image.Resampling.NEAREST)
        canvas=Image.new('RGBA',(16,16));canvas.paste(cell,target[:2])
        data=bytes(0 if pixel[3]<128 else min(range(1,len(palette)),key=lambda c:sum((palette[c][j]-pixel[j])**2 for j in range(3))) for pixel in canvas.getdata())
        output=Image.new('RGBA',(16,16));output.putdata([palette[c]+(255 if c else 0,) for c in data])
        output.save(PACK/f'sprites/{name}.png');(PACK/f'rgb565/{name}.idx8').write_bytes(data)
        manifest['assets'][name]={'file':f'sprites/{name}.png','size':[16,16],'pivot':[8,14],'kind':'equipment','category':row['slot'].lower()}
        index['assets'][name]={'file':f'{name}.idx8','width':16,'height':16,'bytes':256}
        # Register the actual occupied handle pixel closest to the established grip.
        gx,gy=attachments['grips'][base]
        candidates=[(px,py) for py in range(16) for px in range(16) if data[py*16+px]]
        grip=min(candidates,key=lambda p:(p[0]-gx)**2+(p[1]-gy)**2)
        assert (grip[0]-gx)**2+(grip[1]-gy)**2<=4,name
        attachments['grips'][name]=list(grip)
    for path,data in [('assets.json',manifest),('rgb565/index.json',index),('equipment_attachments.json',attachments)]:
        (PACK/path).write_text(json.dumps(data,indent=2)+'\n')

if __name__=='__main__':main()
