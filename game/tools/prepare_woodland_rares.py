#!/usr/bin/env python3
"""Import generated rare-equipment atlases using established masks and grips.

Generation prompts/source images are retained in source/woodland_rares. Only fit,
quantize, and enforce existing attachment geometry here; no procedural artwork.
"""
import json
from pathlib import Path
from PIL import Image
PACK=Path(__file__).resolve().parents[1]/'assets/woodland'
def main():
    manifest=json.loads((PACK/'assets.json').read_text());index=json.loads((PACK/'rgb565/index.json').read_text())
    attachments=json.loads((PACK/'equipment_attachments.json').read_text())
    palette=[tuple(bytes.fromhex(c[1:])) for c in json.loads((PACK/'palette.json').read_text())['colors']]
    rows=json.loads((PACK/'woodland_rare_equipment.json').read_text())
    def emit(name,base,cell,locked):
        meta=manifest['assets'][base];old=Image.open(PACK/meta['file']).convert('RGBA')
        bounds=old.getchannel('A').getbbox();mask=cell.getchannel('A').point(lambda a:255 if a>=128 else 0)
        assert mask.getbbox(),name
        fitted=cell.crop(mask.getbbox()).resize((bounds[2]-bounds[0],bounds[3]-bounds[1]),Image.Resampling.NEAREST)
        canvas=Image.new('RGBA',old.size);canvas.paste(fitted,bounds[:2]);data=bytearray()
        for pixel,original in zip(canvas.getdata(),old.getdata()):
            opaque=original[3] if locked else pixel[3]>=128
            data.append(min(range(1,64),key=lambda c:sum((palette[c][j]-pixel[j])**2 for j in range(3))) if opaque else 0)
        result=Image.new('RGBA',old.size);result.putdata([palette[c]+(255 if c else 0,) for c in data])
        result.save(PACK/f'sprites/{name}.png');(PACK/f'rgb565/{name}.idx8').write_bytes(data)
        manifest['assets'][name]={**meta,'file':f'sprites/{name}.png'}
        index['assets'][name]={**index['assets'][base],'file':f'{name}.idx8'}
        return data,old.width
    def cell(source,x,y,w,h):
        return source.crop((round(x*source.width/w),round(y*source.height/h),round((x+1)*source.width/w),round((y+1)*source.height/h)))
    source=Image.open(PACK/'source/woodland_rares/weapons.png').convert('RGBA')
    layout=json.loads((PACK/'source/woodland_rares/weapons_layout.json').read_text())
    for i,row in enumerate(rows['weapons']):
        y,x=divmod(i,3);base=layout[y][x];name='equip_'+row['name'].lower()
        data,width=emit(name,base,cell(source,x,y,3,3),False)
        gx,gy=(8,11) if row['slot']=='STAFF' else attachments['grips'][base]
        occupied=[(x,y) for y in range(len(data)//width) for x in range(width) if data[y*width+x]]
        grip=min(occupied,key=lambda p:(p[0]-gx)**2+(p[1]-gy)**2)
        assert (grip[0]-gx)**2+(grip[1]-gy)**2<=9,name
        attachments['grips'][name]=list(grip)
    layout=json.loads((PACK/'source/woodland_rares/armor_layout.json').read_text())
    for set_index,set_name in enumerate(['fernweave','stonepatch','rainthread']):
        source=Image.open(PACK/f'source/woodland_rares/{set_name}.png').convert('RGBA')
        for y in range(3):
            target=rows['armor'][set_index*3+y]['name'].lower()
            for x,base in enumerate(layout[y]):
                name='item_'+target if x==0 else 'equip_'+target+'_'+'_'.join(base.split('_')[-2:])
                emit(name,base,cell(source,x,y,9,3),True)
    for name,data in [('assets.json',manifest),('rgb565/index.json',index),('equipment_attachments.json',attachments)]:
        (PACK/name).write_text(json.dumps(data,indent=2)+'\n')
if __name__=='__main__':main()
