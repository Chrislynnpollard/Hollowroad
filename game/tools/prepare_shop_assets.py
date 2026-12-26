#!/usr/bin/env python3
"""Slice source artwork, normalize with nearest sampling, and lock to woodland palette.
Source boxes use original image coordinates; source images never enter firmware.
"""
import argparse
import json
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
PACK = ROOT / 'assets/woodland'
# Boxes measured in the 800px authoring preview, converted to source pixels below.
CUTS = {
    'gold_coins': ((306, 69, 378, 127), (16, 16), (8, 14)),
    'imp_merchant': ((42, 158, 136, 269), (32, 32), (16, 30)),
    'shop_counter': ((25, 412, 209, 500), (48, 24), (24, 23)),
    'shop_crate': ((473, 419, 556, 499), (16, 16), (8, 15)),
    'shop_lantern': ((701, 416, 746, 499), (16, 16), (8, 15)),
}


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--source-dir', type=Path, default=ROOT.parent)
    args = parser.parse_args()
    source = Image.open(args.source_dir / 'Modular Red Imp Merchant Shop Sprite Sheet-2.png').convert('RGBA')
    tiles = Image.open(args.source_dir / 'Rundown Woodland Shop Tile Sheet-3.png').convert('RGBA')
    palette = [tuple(bytes.fromhex(c[1:])) for c in json.loads((PACK/'palette.json').read_text())['colors']]
    manifest = json.loads((PACK/'assets.json').read_text())
    index = json.loads((PACK/'rgb565/index.json').read_text())
    out = PACK/'sprites'; out.mkdir(exist_ok=True)
    previews = PACK/'previews'; previews.mkdir(exist_ok=True)
    recipes = dict(CUTS)
    recipes['shop_floor'] = ((8, 8, 307, 404), (16, 16), (0, 0))
    catalog = Image.new('RGBA', (160, 192), tuple(palette[36])+(255,))
    for n, (name, (box, size, pivot)) in enumerate(recipes.items()):
        if name == 'shop_floor':
            crop = tiles.crop(box)
        else:
            box = tuple(round(v * source.width / 800) for v in box)
            crop = source.crop(box)
        image = crop.resize(size, Image.Resampling.NEAREST)
        ids = []
        for r,g,b,a in image.getdata():
            if name != 'shop_floor' and (a < 128 or max(r,g,b) <= 12):
                ids.append(0)
            else:
                ids.append(min(range(1,64), key=lambda i: sum((v-c)**2 for v,c in zip((r,g,b),palette[i]))))
        native = Image.new('RGBA',size)
        native.putdata([palette[i]+(255 if i else 0,) for i in ids])
        native.save(out/(name+'.png'))
        payload = bytes(ids); (PACK/'rgb565'/(name+'.idx8')).write_bytes(payload)
        manifest['assets'][name] = {'file': 'sprites/'+name+'.png', 'size': list(size), 'pivot': list(pivot), 'kind': 'tile' if name == 'shop_floor' else 'item' if name == 'gold_coins' else 'prop', 'sort_mode': 'foot_y'}
        index['assets'][name] = {'file': name+'.idx8', 'width': size[0], 'height': size[1], 'bytes': len(payload)}
        catalog.alpha_composite(native, ((n%3)*52, (n//3)*48))
    # Include existing production hero and cabin for scale/color review.
    for name, xy in [('hero_melee_south_idle', (0,152)), ('cabin_ruined', (64,128))]:
        meta=index['assets'][name]
        ids=(PACK/'rgb565'/meta['file']).read_bytes()
        native=Image.new('RGBA',(meta['width'],meta['height']))
        native.putdata([palette[i]+(255 if i else 0,) for i in ids])
        catalog.alpha_composite(native, xy)
    catalog.save(previews/'shop_native.png')
    catalog.resize((640,768),Image.Resampling.NEAREST).save(previews/'shop_4x.png')
    (PACK/'assets.json').write_text(json.dumps(manifest,indent=2)+'\n')
    (PACK/'rgb565/index.json').write_text(json.dumps(index,indent=2)+'\n')
    (PACK/'shop_sources.json').write_text(json.dumps({'source_files': ['Modular Red Imp Merchant Shop Sprite Sheet-2.png','Rundown Woodland Shop Tile Sheet-3.png'], 'merchant_preview_width':800, 'cuts':recipes, 'note':'Cabin composition is a reference only. Existing overhead cabin exterior is preserved.'},indent=2)+'\n')
    print('Exported six native assets using unchanged 64-color palette.')

if __name__ == '__main__': main()
