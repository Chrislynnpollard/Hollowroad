#!/usr/bin/env python3
"""Export ground-direction variants while keeping fence posts upright."""
import json
from pathlib import Path
from PIL import Image, ImageDraw

PACK = Path(__file__).resolve().parents[1] / 'assets/woodland'


def main():
    manifest=json.loads((PACK/'assets.json').read_text())
    index=json.loads((PACK/'rgb565/index.json').read_text())
    palette=[tuple(bytes.fromhex(c[1:])) for c in json.loads((PACK/'palette.json').read_text())['colors']]
    preview=Image.new('RGBA',(4*64,2*64),(41,48,37,255))
    for row,family in enumerate(('fence_broken','fallen_log')):
        original=manifest['assets'][family]
        info=index['assets'][family]
        data=(PACK/'rgb565'/info['file']).read_bytes()
        base=Image.new('RGBA',tuple(original['size']))
        base.putdata([palette[i]+(255 if i else 0,) for i in data])
        source=Image.open(PACK/'source'/f'{family}_upright_source.png').convert('RGBA')
        alpha=source.getchannel('A').point(lambda a:255 if a>=72 else 0)
        source=source.crop(alpha.getbbox())
        size=(28,40) if family=='fence_broken' else (24,40)
        source.thumbnail((size[0]-2,size[1]-2),Image.Resampling.NEAREST)
        native=Image.new('RGBA',size)
        native.alpha_composite(source,((size[0]-source.width)//2,size[1]-1-source.height))
        pivot=[size[0]//2,size[1]-2]
        shape={'shape':'ellipse','center':[size[0]//2,28 if row==0 else 25],
               'radii':[10,11] if row==0 else [7,12]}
        variants=((family,base,original['pivot'],original['collision']),
                  (family+'_reverse',base.transpose(Image.Transpose.FLIP_LEFT_RIGHT),None,None),
                  (family+'_nw_se',native,pivot,shape),
                  (family+'_ne_sw',native.transpose(Image.Transpose.FLIP_LEFT_RIGHT),None,None))
        for column,(name,image,anchor,collision) in enumerate(variants):
            if column in (1,3):
                template=original if column==1 else {'pivot':pivot,'collision':shape}
                anchor=[image.width-1-template['pivot'][0],template['pivot'][1]]
                collision=json.loads(json.dumps(template['collision']))
                collision['center'][0]=image.width-1-collision['center'][0]
            if column:
                values=[]
                for r,g,b,a in image.getdata():
                    values.append(0 if a<72 else min(range(1,64),key=lambda i:sum((v-q)**2 for v,q in zip((r,g,b),palette[i]))))
                image=Image.new('RGBA',image.size)
                image.putdata([palette[i]+(255 if i else 0,) for i in values])
                image.save(PACK/'sprites'/f'{name}.png')
                (PACK/'rgb565'/f'{name}.idx8').write_bytes(bytes(values))
                manifest['assets'][name]={'file':f'sprites/{name}.png','size':list(image.size),'pivot':anchor,
                    'collision':collision,'kind':'prop','sort_mode':'foot_y','family':family,
                    'orientation':('reverse','nw_se','ne_sw')[column-1]}
                index['assets'][name]={'file':f'{name}.idx8','width':image.width,'height':image.height,'bytes':len(values)}
            preview.alpha_composite(image,(column*64+(64-image.width)//2,row*64+48-image.height))
            ImageDraw.Draw(preview).text((column*64+2,row*64+52),('E-W','W-E','NW-SE','NE-SW')[column],fill='white')
    (PACK/'assets.json').write_text(json.dumps(manifest,indent=2)+'\n')
    (PACK/'rgb565/index.json').write_text(json.dumps(index,indent=2)+'\n')
    preview.resize((1024,512),Image.Resampling.NEAREST).save(PACK/'previews/woodland_prop_orientations.png')
    print('Exported six fence/log direction variants with mirrored ground collisions.')


if __name__=='__main__':
    main()
