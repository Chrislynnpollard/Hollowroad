#!/usr/bin/env python3
"""Export the beginner chicken and renewable apple-tree sprites."""
import json
from pathlib import Path
from PIL import Image
ROOT=Path(__file__).resolve().parents[1]; PACK=ROOT/'assets'/'woodland'
manifest=json.loads((PACK/'assets.json').read_text()); index=json.loads((PACK/'rgb565'/'index.json').read_text())
palette=[tuple(bytes.fromhex(c[1:])) for c in json.loads((PACK/'palette.json').read_text())['colors']]
source=Image.open(PACK/'source'/'beginner_wildlife_source.png').convert('RGBA')

def export(name, crop, size, pivot, kind, extra=None, replacements=None):
    image=source.crop(crop); bounds=image.getchannel('A').getbbox()
    if not bounds: raise ValueError(f'empty source for {name}')
    image=image.crop(bounds); image.thumbnail((size[0]-2,size[1]-2),Image.Resampling.NEAREST)
    canvas=Image.new('RGBA',size); canvas.alpha_composite(image,((size[0]-image.width)//2,size[1]-1-image.height))
    ids=[]
    for r,g,b,a in canvas.getdata():
        ids.append(0 if a<72 else min(range(1,64),key=lambda i:(r-palette[i][0])**2+(g-palette[i][1])**2+(b-palette[i][2])**2))
    if replacements:
        ids=[replacements.get(str(pixel),pixel) for pixel in ids]
    locked=Image.new('RGBA',size); locked.putdata([palette[i]+(255 if i else 0,) for i in ids])
    locked.save(PACK/'sprites'/f'{name}.png'); (PACK/'rgb565'/f'{name}.idx8').write_bytes(bytes(ids))
    meta={'file':f'sprites/{name}.png','size':list(size),'pivot':list(pivot),'kind':kind}
    if extra: meta.update(extra)
    manifest['assets'][name]=meta; index['assets'][name]={'file':f'{name}.idx8','width':size[0],'height':size[1],'bytes':len(ids)}
    return locked
chicken=export('chicken',(0,0,source.width//2,source.height),(24,24),(12,22),'enemy',{'enemy':'chicken'})
tree=export('apple_tree',(source.width//2,0,source.width,source.height),(40,48),(20,46),'forage',{'resource':'apple','collision':{'shape':'ellipse','center':[20,42],'radii':[7,4]}})
bare=tree.copy(); bare_pixels=[]
leaf=min(range(1,64),key=lambda i:(palette[i][0]-65)**2+(palette[i][1]-85)**2+(palette[i][2]-49)**2)
for r,g,b,a in bare.getdata():
    bare_pixels.append(palette[leaf]+(a,) if a and r>g*1.35 and r>b*1.25 else (r,g,b,a))
bare.putdata(bare_pixels); bare.save(PACK/'sprites'/'apple_tree_bare.png')
bare_ids=[]
for r,g,b,a in bare.getdata():
    bare_ids.append(0 if a<72 else min(range(1,64),key=lambda i:(r-palette[i][0])**2+(g-palette[i][1])**2+(b-palette[i][2])**2))
(PACK/'rgb565'/'apple_tree_bare.idx8').write_bytes(bytes(bare_ids))
manifest['assets']['apple_tree_bare']={'file':'sprites/apple_tree_bare.png','size':[40,48],'pivot':[20,46],'kind':'forage','resource':'apple_depleted'}
index['assets']['apple_tree_bare']={'file':'apple_tree_bare.idx8','width':40,'height':48,'bytes':len(bare_ids)}
preview=Image.new('RGBA',(80,48),(24,28,28,255)); preview.alpha_composite(chicken,(8,24)); preview.alpha_composite(tree,(38,0)); preview.resize((640,384),Image.Resampling.NEAREST).save(PACK/'previews'/'beginner_wildlife_8x.png')
(PACK/'assets.json').write_text(json.dumps(manifest,indent=2)+'\n'); (PACK/'rgb565'/'index.json').write_text(json.dumps(index,indent=2)+'\n')
print('Exported chicken and apple_tree.')

# Town hens and rooster have their own source atlas.
from prepare_town_life_assets import main as prepare_town_life
prepare_town_life()
