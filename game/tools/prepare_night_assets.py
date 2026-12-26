#!/usr/bin/env python3
"""Export native pixel source for lights and sky icons, using the woodland palette."""
import json
from pathlib import Path
from PIL import Image, ImageDraw

ROOT=Path(__file__).resolve().parents[1]
PACK=ROOT/'assets/woodland'

def main():
    source=json.loads((PACK/'source/night_lights.json').read_text())
    colors=[tuple(bytes.fromhex(c[1:])) for c in json.loads((PACK/'palette.json').read_text())['colors']]
    manifest=json.loads((PACK/'assets.json').read_text())
    index=json.loads((PACK/'rgb565/index.json').read_text())
    preview=Image.new('RGB',(512,320),'#18201b');draw=ImageDraw.Draw(preview)
    for n,(name,meta) in enumerate(source['assets'].items()):
        width,height=meta['size']
        assert len(meta['rows'])==height and all(len(row)==width for row in meta['rows'])
        ids=bytes(source['palette_indices'][c] for row in meta['rows'] for c in row)
        image=Image.new('RGBA',(width,height))
        image.putdata([colors[i]+(255 if i else 0,) for i in ids])
        image.save(PACK/'sprites'/f'{name}.png')
        (PACK/'rgb565'/f'{name}.idx8').write_bytes(ids)
        manifest['assets'][name]={'file':f'sprites/{name}.png','size':[width,height],
            'pivot':meta['pivot'],'kind':meta['kind'],'source':'source/night_lights.json',
            'frame_ms':source['frame_ms'].get(name.split('_')[1],0)}
        index['assets'][name]={'file':f'{name}.idx8','width':width,'height':height,'bytes':len(ids)}
        # Four columns, one family per row; nearest sampling preserves every pixel.
        if 'phase_' in name:
            row=3;column=('day','night','dusk','dawn').index(name.rsplit('_',1)[-1])
        else:
            row={'torch':0,'lantern':1,'campfire':2}[name.split('_')[1]];column=int(name[-1])
        x=column*128;y=row*80
        enlarged=image.resize((width*3,height*3),Image.Resampling.NEAREST)
        preview.paste(enlarged,(x+10,y),enlarged)
        draw.text((x+3,y+70),name.replace('night_',''),fill='#eed28b')
    (PACK/'assets.json').write_text(json.dumps(manifest,indent=2)+'\n')
    (PACK/'rgb565/index.json').write_text(json.dumps(index,indent=2)+'\n')
    preview.save(PACK/'previews/night_lights.png')
    print('Exported 16 palette-locked night lighting assets.')

if __name__=='__main__':main()
