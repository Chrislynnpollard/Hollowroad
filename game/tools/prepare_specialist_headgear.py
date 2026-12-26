#!/usr/bin/env python3
"""Export authored pixel-pattern headgear into the established indexed asset pack."""
import json
from pathlib import Path
from PIL import Image
ROOT=Path(__file__).resolve().parents[1]
PACK=ROOT/'assets/woodland'
# Source pixels, not recolours of an existing helmet. '.' is transparent.
HOOD=[
'.....ooo.....','....ohhho....','...ohhhmho...','..ohhhmmmho..',
'.ohhhmmmmhho.','.ohhmmmmmhho.','.ohhmmmmmhho.',
'.ohhmooomhho.','.ohmo...omho.','.omo.....omo.',
'.oo.......oo.','..o.......o..']
KETTLE=[
'...............','.....ooooo.....','...oohhhhh oo...'.replace(' ',''),
'..ohhhhhhhhho..','..ohhhmmmmhho..','..ohhmmmmmmho..',
'..ohmmmmmmmho..','.oohhhhhhhhhoo.','ohhhhhhhhhhhhho',
'.ooooooooooooo.','...o.......o...','...o.......o...']
COLORS={
'ranger_hood':{'o':'#202b22','h':'#a7ad69','m':'#526941','a':'#e2cca0'},
'runestitched_hood':{'o':'#202332','h':'#8986b3','m':'#464765','a':'#80d5d5'},
'iron_kettle_helm':{'o':'#242929','h':'#c4c5b0','m':'#727f7c','a':'#e5dec1'}}

def main():
    palette=json.loads((PACK/'palette.json').read_text())['colors']
    rgb=[tuple(bytes.fromhex(c[1:])) for c in palette]
    manifest=json.loads((PACK/'assets.json').read_text())
    index=json.loads((PACK/'rgb565/index.json').read_text())
    def export(name,pixels,kind,extra,pivot):
        image=Image.new('RGBA',(len(pixels[0]),len(pixels)))
        ids=[]
        for row in pixels:
            for color in row:
                if color is None: ids.append(0);continue
                ids.append(min(range(1,len(rgb)),key=lambda i:sum((a-b)**2 for a,b in zip(color,rgb[i]))))
        image.putdata([rgb[i]+(255 if i else 0,) for i in ids])
        image.save(PACK/f'sprites/{name}.png')
        (PACK/f'rgb565/{name}.idx8').write_bytes(bytes(ids))
        manifest['assets'][name]={'file':f'sprites/{name}.png','size':list(image.size),'pivot':pivot,'kind':kind,**extra}
        index['assets'][name]={'file':f'{name}.idx8','width':image.width,'height':image.height,'bytes':len(ids)}
    for name,colors in COLORS.items():
        pattern=KETTLE if name=='iron_kettle_helm' else HOOD
        colors={k:tuple(bytes.fromhex(v[1:])) for k,v in colors.items()}
        for direction in ('north','east','south','west'):
            for pose in ('idle','action'):
                pixels=[[None]*32 for _ in range(32)]
                for y,row in enumerate(pattern):
                    for x,c in enumerate(row):
                        if c!='.': pixels[y][(32-len(row))//2+x]=colors[c]
                if direction=='north':
                    for y in range(7,11):
                        for x in range(12,20):pixels[y][x]=colors['m']
                elif direction in ('east','west'):
                    # Hood opening stays on the face side.
                    face=19 if direction=='east' else 12
                    for y in range(7,11):pixels[y][face]=None
                if name=='ranger_hood':
                    for x,y in [(21,0),(21,1),(20,2),(20,3),(19,4)]:pixels[y][x]=colors['a']
                elif name=='runestitched_hood':
                    for x,y in [(15,2),(16,3),(15,4),(14,3)]:pixels[y][x]=colors['a']
                export(f'equip_{name}_{direction}_{pose}',pixels,'equipment_overlay',{'slot':'head','direction':direction,'state':pose},[16,30])
                if direction=='south' and pose=='idle':
                    icon=[[None]*16 for _ in range(16)]
                    for y in range(12):
                        for x in range(16):icon[y+1][x]=pixels[y][x+8]
                    export(f'item_{name}',icon,'item',{'slot':'head'},[8,14])
    (PACK/'assets.json').write_text(json.dumps(manifest,indent=2)+'\n')
    (PACK/'rgb565/index.json').write_text(json.dumps(index,indent=2)+'\n')
if __name__=='__main__':main()
