#!/usr/bin/env python3
"""Fit and palette-quantize the retained generated graveyard atlas."""
import json
from pathlib import Path
from PIL import Image, ImageDraw

PACK = Path(__file__).resolve().parents[1] / 'assets/woodland'

def main():
    source = Image.open(PACK/'source/graveyard/atlas.png').convert('RGBA')
    manifest = json.loads((PACK/'assets.json').read_text())
    index = json.loads((PACK/'rgb565/index.json').read_text())
    palette = [tuple(bytes.fromhex(c[1:])) for c in json.loads((PACK/'palette.json').read_text())['colors']]
    names = ['graveyard_headstone', 'graveyard_cross', 'graveyard_mound', 'graveyard_keeper',
             'graveyard_fence_h', 'graveyard_fence_v', 'graveyard_gate_closed', 'graveyard_gate_open']
    names += [f'grave_revenant_{direction}_{pose}' for pose in ('idle', 'walk')
              for direction in ('north', 'east', 'south', 'west')]
    cells = []
    for n in range(16):
        x,y=n%4,n//4
        cell=source.crop((x*source.width//4,y*source.height//4,(x+1)*source.width//4,(y+1)*source.height//4))
        cell.putalpha(cell.getchannel('A').point(lambda a: 255 if a>=128 else 0))
        cells.append(cell.crop(cell.getbbox()))
    enemy_scale=min(27/max(c.width for c in cells[8:]),27/max(c.height for c in cells[8:]))
    board=Image.new('RGB',(640,640),'#28332d'); labels=ImageDraw.Draw(board)
    nearest={}
    for n,(name,cell) in enumerate(zip(names,cells)):
        size=(64,48) if n in (6,7) else (16,40) if n==5 else (32,32)
        pivot=(size[0]//2,size[1]-2)
        fit=(size[0],size[1]-2) if n in (4,5,6,7) else (20,24) if n<2 else (26,26)
        scale=enemy_scale if n>=8 else min(fit[0]/cell.width,fit[1]/cell.height)
        cell=cell.resize((max(1,round(cell.width*scale)),max(1,round(cell.height*scale))),Image.Resampling.NEAREST)
        native=Image.new('RGBA',size); native.alpha_composite(cell,((size[0]-cell.width)//2,pivot[1]-cell.height))
        data=[]
        for r,g,b,a in native.getdata():
            key=(r,g,b)
            if a and key not in nearest:
                nearest[key]=min(range(1,64),key=lambda i:sum((v-c)**2 for v,c in zip(key,palette[i])))
            data.append(nearest[key] if a else 0)
        native.putdata([palette[i]+(255 if i else 0,) for i in data])
        native.save(PACK/f'sprites/{name}.png'); (PACK/f'rgb565/{name}.idx8').write_bytes(bytes(data))
        meta=dict(file=f'sprites/{name}.png',size=list(size),pivot=list(pivot),sort_mode='foot_y',
                  kind='enemy' if n>=8 else 'prop',source='source/graveyard/atlas.png')
        # Structural art remains resident: missing SD must never hide a barrier.
        # Small enemy animations stream; one idle frame is the resident fallback.
        if n>=8 and n!=10: meta['storage']='sd'
        if n<2: meta['collision']=dict(shape='rect',rect=[9,25,14,5])
        if n==4: meta['collision']=dict(shape='rect',rect=[0,26,32,6])
        if n==5: meta['collision']=dict(shape='rect',rect=[6,6,4,32])
        manifest['assets'][name]=meta
        index['assets'][name]=dict(file=f'{name}.idx8',width=size[0],height=size[1],bytes=len(data))
        enlarged=native.resize((size[0]*2,size[1]*2),Image.Resampling.NEAREST)
        board.paste(enlarged,(n%4*160+(160-enlarged.width)//2,n//4*160+15),enlarged)
        labels.text((n%4*160+4,n//4*160+128),name.replace('graveyard_','').replace('grave_revenant_',''),fill='white')
    (PACK/'assets.json').write_text(json.dumps(manifest,indent=2)+'\n')
    (PACK/'rgb565/index.json').write_text(json.dumps(index,indent=2)+'\n')
    board.save(PACK/'previews/graveyard/artwork.png')

if __name__=='__main__': main()
