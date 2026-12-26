#!/usr/bin/env python3
"""Export the authored spear pixel pattern into the existing indexed equipment pack."""
import json
from pathlib import Path
from PIL import Image
ROOT=Path(__file__).resolve().parents[1]
PACK=ROOT/'assets/woodland'
# Upright shaft; runtime rotates around the grip for directional thrusts.
PATTERN=[
'....t....','...tlt...','...tlt...','..tlllt..','...tlt...',
'....w....','..g.w....','...gw....','....wg...',
'....w.g..','....w....','..g.w....','...gw....',
'....w....','....w....','....w....','....w....',
'....w....','....w....','....w....','....w....',
'....w....','....w....','....w....','....w....',
'....w....','....w....','....w....','....w....',
'....w....','....w....','....w....','....w....',
'....w....','....w....','....w....']
COLORS={'t':'#35432d','l':'#bac081','w':'#967040','g':'#526941'}

def main():
    palette=json.loads((PACK/'palette.json').read_text())['colors']
    rgb=[tuple(bytes.fromhex(c[1:])) for c in palette]
    colors={k:min(range(1,len(rgb)),key=lambda i:sum((a-b)**2 for a,b in zip(tuple(bytes.fromhex(v[1:])),rgb[i]))) for k,v in COLORS.items()}
    manifest=json.loads((PACK/'assets.json').read_text())
    index=json.loads((PACK/'rgb565/index.json').read_text())
    def export(name,pattern,kind,pivot):
        ids=bytes(colors.get(c,0) for row in pattern for c in row)
        im=Image.new('RGBA',(len(pattern[0]),len(pattern)))
        im.putdata([rgb[i]+(255 if i else 0,) for i in ids])
        im.save(PACK/f'sprites/{name}.png')
        (PACK/f'rgb565/{name}.idx8').write_bytes(ids)
        manifest['assets'][name]={'file':f'sprites/{name}.png','size':list(im.size),'pivot':pivot,'kind':kind}
        index['assets'][name]={'file':f'{name}.idx8','width':im.width,'height':im.height,'bytes':len(ids)}
    export('equip_bramble_spear',PATTERN,'equipment',[4,24])
    icon=[list('.'*16) for _ in range(16)]
    for n in range(2,15):icon[16-n][n]='w'
    for x,y,c in [(12,1,'t'),(13,1,'t'),(14,1,'l'),(14,2,'t'),(13,2,'l'),(12,2,'t'),(13,3,'t'),(9,5,'g'),(8,5,'g'),(7,9,'g'),(8,9,'g')]:icon[y][x]=c
    export('item_bramble_spear',icon,'item',[8,14])
    attachments=json.loads((PACK/'equipment_attachments.json').read_text())
    attachments['grips']['equip_bramble_spear']=[4,24]
    for path,data in [('assets.json',manifest),('rgb565/index.json',index),('equipment_attachments.json',attachments)]:
        (PACK/path).write_text(json.dumps(data,indent=2)+'\n')
if __name__=='__main__':main()
