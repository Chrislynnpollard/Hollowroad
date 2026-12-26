#!/usr/bin/env python3
"""Slice the authored town-life atlas into palette-locked runtime assets."""
import json
from pathlib import Path
from PIL import Image

PACK = Path(__file__).resolve().parents[1] / 'assets/woodland'
SOURCE = PACK / 'source/frontier'


def main():
    recipe = json.loads((SOURCE / 'town_life.json').read_text())
    sheet = Image.open(SOURCE / recipe['source']).convert('RGBA')
    palette = [tuple(bytes.fromhex(c[1:])) for c in json.loads((PACK/'palette.json').read_text())['colors']]
    manifest = json.loads((PACK/'assets.json').read_text())
    index = json.loads((PACK/'rgb565/index.json').read_text())
    board = Image.new('RGBA', (320, 256), '#202c25')
    for number, (name, spec) in enumerate(recipe['assets'].items()):
        image = sheet.crop(tuple(spec['crop']))
        bounds = image.getchannel('A').point(lambda a: 255 if a >= 96 else 0).getbbox()
        if not bounds:
            raise ValueError(f'Empty sprite: {name}')
        image = image.crop(bounds)
        width, height = spec['size']
        image.thumbnail((width-2, height-2), Image.Resampling.NEAREST)
        canvas = Image.new('RGBA', (width,height))
        canvas.alpha_composite(image, ((width-image.width)//2, height-2-image.height))
        ids = bytes(0 if a < 96 else min(range(1,64), key=lambda i: sum((v-c)**2 for v,c in zip((r,g,b),palette[i]))) for r,g,b,a in canvas.getdata())
        canvas.putdata([palette[i]+(255 if i else 0,) for i in ids])
        canvas.save(PACK/'sprites'/f'{name}.png')
        (PACK/'rgb565'/f'{name}.idx8').write_bytes(ids)
        manifest['assets'][name] = {'file':f'sprites/{name}.png','size':[width,height], 'pivot':spec['pivot'], 'kind':spec['kind'], 'source':'source/frontier/'+recipe['source']}
        index['assets'][name] = {'file':f'{name}.idx8','width':width,'height':height,'bytes':len(ids)}
        board.alpha_composite(canvas, ((number%4)*80, (number//4)*64))
    (PACK/'assets.json').write_text(json.dumps(manifest,indent=2)+'\n')
    (PACK/'rgb565/index.json').write_text(json.dumps(index,indent=2)+'\n')
    board.resize((1280,1024),Image.Resampling.NEAREST).save(PACK/'previews/frontier/town_life_4x.png')


if __name__ == '__main__':
    main()
