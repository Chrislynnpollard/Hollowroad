#!/usr/bin/env python3
"""Slice the generated Quarry Iron atlas into icons and pose-matched layers.

The generated source is a four-column, three-row atlas. Its first two rows
contain the exact idle/action pose references; the final row contains icons.
This exporter only normalizes, segments and palette-locks that source art.
It does not generate replacement artwork or overwrite an existing armor set.
"""
import json
from collections import deque
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
PACK = ROOT / 'assets/woodland'
DIRECTIONS = ('north', 'east', 'south', 'west')
STATES = ('idle', 'action')
SLOTS = ('helm', 'mail', 'greaves')
PALETTE = [tuple(bytes.fromhex(c[1:])) for c in
           json.loads((PACK / 'palette.json').read_text())['colors']]


def lock(image):
    ids = []
    for r, g, b, a in image.getdata():
        ids.append(0 if a < 128 else min(range(1, len(PALETTE)),
                   key=lambda i: sum((v-q)**2 for v, q in zip((r,g,b), PALETTE[i]))))
    result = Image.new('RGBA', image.size)
    result.putdata([PALETTE[i] + (255 if i else 0,) for i in ids])
    return result, bytes(ids)


def equipment_only(image):
    """Remove exposed skin patches; keep isolated copper rivets and buckles."""
    result = image.copy()
    warm = {(x,y) for y in range(image.height) for x in range(image.width)
            if (lambda p: p[3]>=128 and p[0]>130 and p[0]>p[1]+30
                and p[1]>p[2]+20)(image.getpixel((x,y)))}
    while warm:
        start = warm.pop()
        component, todo = {start}, deque([start])
        while todo:
            x,y = todo.popleft()
            for point in ((x-1,y),(x+1,y),(x,y-1),(x,y+1)):
                if point in warm:
                    warm.remove(point); component.add(point); todo.append(point)
        if len(component)>2:
            for point in component:
                result.putpixel(point,(0,0,0,0))
    return result


def fit_helmet(layer, base):
    """Cover the old hood fringe using adjacent pixels of the source helmet.

    Base poses have different pointed hood outlines. Leaving those exposed
    under a round helmet would show green cloth along its lower edge. Extend
    only into the old hood mask, using the nearest authored steel edge color.
    Neck, skin and hands are never included in this registration mask.
    """
    steel = [(x,y,layer.getpixel((x,y))) for y in range(12) for x in range(32)
             if layer.getpixel((x,y))[3]>=128
             and max(layer.getpixel((x,y))[:3])-min(layer.getpixel((x,y))[:3])<45]
    for y in range(12):
        for x in range(32):
            r,g,b,a = base.getpixel((x,y))
            hood = a and (y<10 or (r,g,b) in (PALETTE[1],PALETTE[58],PALETTE[59],PALETTE[60]))
            if hood and layer.getpixel((x,y))[3]<128:
                _,_,color = min(steel,key=lambda p:(p[0]-x)**2+(p[1]-y)**2)
                layer.putpixel((x,y),color)


def main():
    source = Image.open(PACK / 'source/quarry_armor_source.png').convert('RGBA')
    # Sample the native grid directly: smooth resizing destroys pixel clusters.
    native = source.resize((128,96), Image.Resampling.NEAREST)
    manifest = json.loads((PACK / 'assets.json').read_text())
    index = json.loads((PACK / 'rgb565/index.json').read_text())

    def export(name,image,kind,extra):
        image,payload = lock(image)
        image.save(PACK / f'sprites/{name}.png')
        (PACK / f'rgb565/{name}.idx8').write_bytes(payload)
        manifest['assets'][name] = {
            'file':f'sprites/{name}.png','size':list(image.size),
            'pivot':[8,14] if kind=='item' else [16,30], 'kind':kind,
            'source':'source/quarry_armor_source.png', **extra}
        index['assets'][name] = {'file':f'{name}.idx8','width':image.width,
                                 'height':image.height,'bytes':len(payload)}
        return image

    icons = []
    for col,slot in enumerate(SLOTS):
        cell = native.crop((col*32,64,col*32+32,96))
        alpha = cell.getchannel('A').point(lambda a:255 if a>=128 else 0)
        cell.putalpha(alpha)
        crop = cell.crop(alpha.getbbox())
        crop.thumbnail((14,14),Image.Resampling.NEAREST)
        icon = Image.new('RGBA',(16,16))
        icon.alpha_composite(crop,((16-crop.width)//2,(16-crop.height)//2))
        icons.append(export(f'item_quarry_{slot}',icon,'item',
                            {'slot':{'helm':'head','mail':'chest','greaves':'pants'}[slot]}))

    preview = Image.new('RGBA',(8*32,5*32),(24,28,28,255))
    source_layers = Image.new('RGBA',(8*32,3*32))
    for col,direction in enumerate(DIRECTIONS):
        for row,state in enumerate(STATES):
            pose = equipment_only(native.crop((col*32,row*32,col*32+32,row*32+32)))
            base = Image.open(PACK / f'sprites/hero_base_{direction}_{state}.png').convert('RGBA')
            layers = {}
            for slot in SLOTS:
                layer = Image.new('RGBA',(32,32))
                if slot=='helm':
                    # Fit the round helmet over the old hood's topmost pixels.
                    layer.alpha_composite(pose.crop((0,2,32,14)),(0,0))
                    fit_helmet(layer,base)
                elif slot=='mail':
                    layer.alpha_composite(pose.crop((0,12,32,24)),(0,12))
                else:
                    # The source skirt belongs to the mail; greaves cover legs.
                    legs = pose.crop((0,24,32,30)).resize((32,8),Image.Resampling.NEAREST)
                    layer.alpha_composite(legs,(0,21))
                layers[slot] = export(f'equip_quarry_{slot}_{direction}_{state}',layer,
                                      'equipment_overlay',{'slot':{'helm':'head','mail':'chest','greaves':'pants'}[slot],
                                                           'direction':direction,'state':state})
            x = (col*2+row)*32
            preview.alpha_composite(base,(x,0))
            for i,slot in enumerate(SLOTS):
                preview.alpha_composite(base,(x,(i+1)*32))
                preview.alpha_composite(layers[slot],(x,(i+1)*32))
                source_layers.alpha_composite(layers[slot],(x,i*32))
            preview.alpha_composite(base,(x,128))
            for slot in ('greaves','mail','helm'):
                preview.alpha_composite(layers[slot],(x,128))

    preview.save(PACK / 'previews/quarry_armor_native.png')
    preview.resize((1024,640),Image.Resampling.NEAREST).save(PACK / 'previews/quarry_armor_4x.png')
    icon_sheet = Image.new('RGBA',(48,16))
    for col,icon in enumerate(icons): icon_sheet.alpha_composite(icon,(col*16,0))
    icon_sheet.resize((384,128),Image.Resampling.NEAREST).save(PACK / 'previews/quarry_icons_8x.png')
    source_layers.save(PACK / 'source/quarry_armor_layers.png')
    (PACK / 'assets.json').write_text(json.dumps(manifest,indent=2)+'\n')
    (PACK / 'rgb565/index.json').write_text(json.dumps(index,indent=2)+'\n')
    print('Exported 3 Quarry Iron icons and 24 equipped layers.')


if __name__=='__main__': main()
