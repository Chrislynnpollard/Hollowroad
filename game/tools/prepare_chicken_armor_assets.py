#!/usr/bin/env python3
"""Export chicken-feather crafting items and pose-matched equipment overlays."""
import json
from pathlib import Path
from PIL import Image, ImageDraw
ROOT=Path(__file__).resolve().parents[1]; PACK=ROOT/'assets'/'woodland'
manifest=json.loads((PACK/'assets.json').read_text()); index=json.loads((PACK/'rgb565'/'index.json').read_text())
palette=[tuple(bytes.fromhex(c[1:])) for c in json.loads((PACK/'palette.json').read_text())['colors']]
source=Image.open(PACK/'source'/'chicken_armor_source.png').convert('RGBA')

def locked(image):
 ids=[]
 for r,g,b,a in image.getdata(): ids.append(0 if a<72 else min(range(1,64),key=lambda i:(r-palette[i][0])**2+(g-palette[i][1])**2+(b-palette[i][2])**2))
 out=Image.new('RGBA',image.size); out.putdata([palette[i]+(255 if i else 0,) for i in ids]); return out,ids

def fit(crop,size,maxsize=None):
 im=source.crop(crop); im=im.crop(im.getchannel('A').getbbox()); im.thumbnail(maxsize or (size[0]-2,size[1]-2),Image.Resampling.NEAREST)
 out=Image.new('RGBA',size); out.alpha_composite(im,((size[0]-im.width)//2,size[1]-1-im.height)); return out

def save(name,image,pivot,kind,extra=None):
 image,ids=locked(image); image.save(PACK/'sprites'/f'{name}.png'); (PACK/'rgb565'/f'{name}.idx8').write_bytes(bytes(ids))
 meta={'file':f'sprites/{name}.png','size':list(image.size),'pivot':list(pivot),'kind':kind}; meta.update(extra or {})
 manifest['assets'][name]=meta; index['assets'][name]={'file':f'{name}.idx8','width':image.width,'height':image.height,'bytes':len(ids)}
 return image
half=source.width//2
# Reduce concepts to wearable layers on the stable 32px hero canvas. These two
# inventory icons are exported separately from the pose-matched equipment layers.
hat_piece=fit((0,0,half,source.height),(15,11),(15,11)).crop((0,0,15,11))
pants_piece=fit((half,0,source.width,source.height),(14,11),(14,11)).crop((0,0,14,11))
hat=Image.new('RGBA',(32,32)); hat.alpha_composite(hat_piece,((32-hat_piece.width)//2,1))
pants=Image.new('RGBA',(32,32)); pants.alpha_composite(pants_piece,((32-pants_piece.width)//2,20))
save('chicken_hat',hat,(16,30),'item',{'slot':'head'})
save('chicken_pants',pants,(16,30),'item',{'slot':'pants'})
# A single feather comes from the white plume portion of the hat concept.
feather_source=source.crop((0,source.height//3,half,source.height)); feather_source=feather_source.crop(feather_source.getchannel('A').getbbox())
feather_source.thumbnail((12,14),Image.Resampling.NEAREST); feather=Image.new('RGBA',(16,16)); feather.alpha_composite(feather_source,((16-feather_source.width)//2,1))
save('chicken_feather',feather,(8,14),'item',{'resource':'feather'})
preview=Image.new('RGBA',(8*32,2*32),(24,28,28,255)); directions=('north','east','south','west')
for d,direction in enumerate(directions):
 for si,state in enumerate(('idle','action')):
  base=Image.open(PACK/'sprites'/f'hero_base_{direction}_{state}.png').convert('RGBA'); hb=base.getchannel('A').getbbox(); top=hb[1] if hb else 4
  # Dress the actual head/leg silhouettes instead of shrinking inventory icons
  # into blurry, identical stickers. Preserve each pose's outlines and gaps.
  hat_overlay=Image.new('RGBA',(32,32))
  for y in range(top,min(top+10,32)):
   for x in range(32):
    r,g,b,a=base.getpixel((x,y))
    if not a: continue
    if max(r,g,b)<65: color=31
    elif y>=top+8: color=50
    else: color=57 if (x+y)%4 else 60
    hat_overlay.putpixel((x,y),palette[color]+(255,))
  head=base.crop((0,top,32,min(top+5,32))).getchannel('A').getbbox()
  cx=(head[0]+head[2])//2
  crest=cx+(2 if direction=='east' else -2 if direction=='west' else 0)
  draw=ImageDraw.Draw(hat_overlay)
  draw.line((crest,max(0,top-1),crest,top+3),fill=palette[46]+(255,),width=2)
  draw.point((crest,max(0,top-1)),fill=palette[48]+(255,))
  pants_overlay=Image.open(PACK/'sprites'/f'equip_cloth_pants_1_{direction}_{state}.png').convert('RGBA')
  for y in range(32):
   for x in range(32):
    r,g,b,a=pants_overlay.getpixel((x,y))
    if not a: continue
    color=31 if max(r,g,b)<65 else (60 if (x+2*y)%4==0 else 57)
    pants_overlay.putpixel((x,y),palette[color]+(255,))
  save(f'equip_chicken_hat_{direction}_{state}',hat_overlay,(16,30),'equipment_overlay',{'slot':'head','direction':direction,'state':state})
  save(f'equip_chicken_pants_{direction}_{state}',pants_overlay,(16,30),'equipment_overlay',{'slot':'pants','direction':direction,'state':state})
  x=(d*2+si)*32; preview.alpha_composite(base,(x,0)); preview.alpha_composite(hat_overlay,(x,0)); preview.alpha_composite(base,(x,32)); preview.alpha_composite(pants_overlay,(x,32))
preview.resize((1024,256),Image.Resampling.NEAREST).save(PACK/'previews'/'chicken_armor_overlays_4x.png')
(PACK/'assets.json').write_text(json.dumps(manifest,indent=2)+'\n'); (PACK/'rgb565'/'index.json').write_text(json.dumps(index,indent=2)+'\n')
print('Exported feather, chicken hat/pants, and 16 pose overlays.')
