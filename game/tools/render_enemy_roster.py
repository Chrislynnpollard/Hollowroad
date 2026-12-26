#!/usr/bin/env python3
"""Make a native-pixel review sheet from existing source sprites (no repainting)."""
from pathlib import Path
import json
from PIL import Image,ImageDraw
from audit_encounters import audit
PACK=Path(__file__).resolve().parents[1]/'assets/woodland'
ENEMIES=[('bristle_boar',('idle','walk','charge')),('slateback_wolf',('idle','walk','bite')),
         ('carrion_hawk',('perched','fly','dive')),('white_tusk',('idle','walk','charge'))]
def main():
    rows=audit();manifest=json.loads((PACK/'assets.json').read_text())['assets']
    sheet=Image.new('RGB',(1024,848),'#20282b');labels=ImageDraw.Draw(sheet)
    for i,(enemy,states) in enumerate(ENEMIES):
        x0=(i%2)*512;y0=(i//2)*424
        levels=sorted({e['level'] for row in rows for e in row['encounters'] if e['enemy']==enemy})
        labels.text((x0+8,y0+6),enemy.replace('_',' ').title()+' | base levels '+','.join(map(str,levels)),fill='white')
        for d,direction in enumerate(('north','east','south','west')):
            labels.text((x0+d*128+32,y0+24),direction.upper(),fill='white')
            for pose,state in enumerate(states):
                name=f'{enemy}_{direction}_{state}';sprite=Image.open(PACK/manifest[name]['file']).convert('RGBA')
                canvas=Image.new('RGBA',(64,64),'#20282b');canvas.alpha_composite(sprite,((64-sprite.width)//2,62-sprite.height))
                sheet.paste(canvas.resize((128,128),Image.Resampling.NEAREST).convert('RGB'),(x0+d*128,y0+40+pose*128))
    target=PACK/'previews/enemy_roster.png';sheet.save(target);print(target)
if __name__=='__main__':main()
