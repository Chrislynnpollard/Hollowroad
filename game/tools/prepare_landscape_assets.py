#!/usr/bin/env python3
"""Author palette-locked regional tiles and tree silhouettes as native pixel art."""
import json,random,math
from PIL import Image,ImageDraw
from landscape import PACK,THEMES
# Ground, shadow, leaf/grass highlight, road, road highlight, flower.
COLORS={
'moss':('#415531','#314029','#62694a','#706148','#93816a','#b1b8db'),
'meadow':('#687747','#4d603c','#8d9958','#9a8259','#b5a177','#ead48c'),
'fen':('#415531','#293c31','#62694a','#635e4c','#96927b','#c3ab7e'),
'slate':('#62694a','#413c39','#838583','#777d78','#a1a69a','#d6d8b4'),
'autumn':('#65633e','#464b30','#909156','#836447','#aa8761','#d4a85f'),
'farmland':('#667448','#4c5835','#8d9857','#897451','#ac946c','#e9cfa0'),
'village':('#68704a','#4b5637','#929965','#8c8270','#b6a58b','#d2b4bc'),
'ash':('#555b52','#363c39','#777c65','#686259','#8d887b','#ad8566')}

def road_pixel(mask,x,y):
 """Quarter-circle bends keep the same eight-pixel mouths as straight roads."""
 corners={3:(15.5,-.5),6:(15.5,15.5),12:(-.5,15.5),9:(-.5,-.5)}
 if mask in corners:
  cx,cy=corners[mask]
  radius2=(x-cx)**2+(y-cy)**2
  return 16<=radius2<=144
 return ((x-7.5)**2+(y-7.5)**2<=24
         or bool(mask&1 and 4<=x<=11 and y<9)
         or bool(mask&2 and x>6 and 4<=y<=11)
         or bool(mask&4 and 4<=x<=11 and y>6)
         or bool(mask&8 and x<9 and 4<=y<=11))

def main():
 palette=[tuple(bytes.fromhex(c[1:])) for c in json.loads((PACK/'palette.json').read_text())['colors']]
 manifest=json.loads((PACK/'assets.json').read_text());index=json.loads((PACK/'rgb565/index.json').read_text())
 def col(s):
  rgb=tuple(bytes.fromhex(s[1:]));return min(range(1,64),key=lambda i:sum((a-b)**2 for a,b in zip(palette[i],rgb)))
 def export(name,im,kind,pivot):
  data=bytes(im.getdata());out=Image.new('RGBA',im.size);out.putdata([palette[c]+(255 if c else 0,) for c in data])
  out.save(PACK/f'sprites/{name}.png');(PACK/f'rgb565/{name}.idx8').write_bytes(data)
  manifest['assets'][name]={'file':f'sprites/{name}.png','size':list(im.size),'pivot':pivot,'kind':kind}
  index['assets'][name]={'file':f'{name}.idx8','width':im.width,'height':im.height,'bytes':len(data)}
  return out
 atlas=Image.new('RGBA',(16*16*4,16*4*len(THEMES)))
 for t,theme in enumerate(THEMES):
  ground,dark,grass,road,light,flower=map(col,COLORS[theme])
  water,deep,glint=map(col,('#316962','#20484a','#5a8d83'))
  originals={}
  for slot in range(256):
   variant,n=divmod(slot,64)
   rng=random.Random(451+t*701+n*31+variant*7907);im=Image.new('P',(16,16),ground);d=ImageDraw.Draw(im)
   for _ in range(3+rng.randrange(5)):
    x,y=rng.randrange(1,15),rng.randrange(1,15);d.point((x,y),fill=grass if rng.random()<.6 else dark)
   if 4<=n<20:
    mask=n-4
    def onroad(x,y):return road_pixel(mask,x,y)
    for y in range(16):
     for x in range(16):
      if onroad(x,y):
       c=road
       if theme in ('slate','village') and (y%5==0 or (x+(y//5%2)*4)%8==0):c=dark
       elif theme in ('autumn','farmland'):
        corners={3:(15.5,-.5),6:(15.5,15.5),12:(-.5,15.5),9:(-.5,-.5)}
        if mask in corners:
         cx,cy=corners[mask];r=math.hypot(x-cx,y-cy)
         if abs(r-5.5)<.55 or abs(r-10.5)<.55:c=dark
        elif x in (5,10) if mask&5 else y in (5,10):c=dark
       elif rng.random()<.09:c=light
       im.putpixel((x,y),c)
   elif 20<=n<24:
    for _ in range(5):
     x,y=rng.randrange(2,13),rng.randrange(2,13)
     d.line((x-1,y,x+1,y),fill=light if theme in ('slate','ash','village') else grass)
   elif 24<=n<28:
    # Flower patches with visible stems and small asymmetric clusters.
    for x,y in [(rng.randrange(3,7),rng.randrange(3,8)),(rng.randrange(9,13),rng.randrange(8,12))][:1+n%2]:
     d.line((x,y,x-1,y+3),fill=dark);d.point((x-2,y+2),fill=grass)
     d.line((x-1,y,x+1,y),fill=flower);d.point((x,y-1),fill=flower);d.point((x,y+1),fill=light)
   elif 28<=n<32:
    for x,y in [(rng.randrange(3,7),rng.randrange(5,10)),(rng.randrange(9,13),rng.randrange(9,13))]:
     if theme in ('slate','ash'):d.polygon([(x-2,y),(x,y-2),(x+2,y-1),(x+3,y+1),(x-2,y+1)],fill=light);d.line((x-2,y+2,x+2,y+2),fill=dark)
     else:d.line((x,y,x-2,y-3),fill=grass);d.line((x,y,x+2,y-4),fill=grass);d.line((x,y,x,y-5),fill=dark)
   elif 32<=n<48:
    mask=n-32;d.rectangle((0,0,15,15),fill=water)
    for _ in range(1+variant%3):
     x,y=rng.randrange(2,11),rng.randrange(3,13)
     d.line((x,y,x+rng.randrange(2,5),y),fill=glint if rng.random()<.45 else deep)
    # Shore edges are contained in the water tile; neighbouring land is dry.
    for edge,bit in enumerate((1,2,4,8)):
     if mask&bit:
      for q in range(16):
       for z in range(2+(q%5==0)):
        xy=[(q,z),(15-z,q),(q,15-z),(z,q)][edge];im.putpixel(xy,grass if z==0 else dark)
    if mask&4 and theme=='fen' and variant!=2:
     x=rng.randrange(3,13);d.line((x,14,x,10),fill=grass);d.point((x,9),fill=flower)
   elif n>=48:
    # Full-width dry boardwalk tile keeps actor clearance at every road mouth.
    d.rectangle((0,0,15,15),fill=road)
    mask=n-48
    if mask&5:
     for y in range(0,16,4):d.line((0,y,15,y),fill=dark);d.line((2,y+1,13,y+1),fill=light)
     d.line((1,0,1,15),fill=light);d.line((14,0,14,15),fill=light)
    else:
     for x in range(0,16,4):d.line((x,0,x,15),fill=dark);d.line((x+1,2,x+1,13),fill=light)
     d.line((0,1,15,1),fill=light);d.line((0,14,15,14),fill=light)
   if 4<=n<20:
    # Worn stones, scattered gravel and short ruts stay inside the road mouth.
    for _ in range(3):
     x,y=rng.randrange(3,13),rng.randrange(3,13)
     if onroad(x,y):
      c=light if rng.random()<.5 else dark
      for px in range(x,min(x+1,12)+1):
       if onroad(px,y):d.point((px,y),fill=c)
   if n>=48:
    x,y=3+variant*3,5+variant*2
    d.ellipse((x-1,y-1,x+1,y+1),fill=dark);d.point((x,y),fill=light)
   if variant and (4<=n<20 or n>=32):
    # Match connection borders exactly; interiors carry the visual variation.
    base=originals[n]
    for q in range(16):
     for xy in ((q,0),(q,15),(0,q),(15,q)):im.putpixel(xy,base.getpixel(xy))
   if not variant:originals[n]=im.copy()
   suffix=f'_v{variant}' if variant else ''
   out=export(f'landscape_{theme}_{n:02}'+suffix,im,'terrain',[0,0])
   atlas.alpha_composite(out,((variant*16+n%16)*16,(t*4+n//16)*16))
 # Preserve the delivered trees' bark, branch clusters and upper-left lighting.
 # Gentle crown offsets create silhouettes without changing the foot or palette.
 tree_sheet=Image.new('RGBA',(8*32,48))
 for tier,family in enumerate(('tree_dead','fir_sparse','birch_sapling','fir_dense')):
  for variant in range(2):
   source=index['assets'][f'{family}_{"a" if variant==0 else "b"}']
   assert (source['width'],source['height'])==(32,48)
   pixels=(PACK/'rgb565'/source['file']).read_bytes()
   im=Image.new('P',(32,48),0)
   for y in range(48):
    offset=(1 if variant==0 else -1) if 8<=y<27 else 0
    if (offset>0 and pixels[y*32+31]) or (offset<0 and pixels[y*32]):offset=0
    for x in range(32):
     color=pixels[y*32+x]
     if color and 0<=x+offset<32:im.putpixel((x+offset,y),color)
   out=export(f'landscape_tree_{tier}_{variant}',im,'prop',[16,46])
   tree_sheet.alpha_composite(out,((tier*2+variant)*32,0))
 (PACK/'assets.json').write_text(json.dumps(manifest,indent=2)+'\n');(PACK/'rgb565/index.json').write_text(json.dumps(index,indent=2)+'\n')
 (PACK/'previews/landscape').mkdir(exist_ok=True)
 atlas.resize((2048,1024),Image.Resampling.NEAREST).save(PACK/'previews/landscape/terrain.png')
 tree_sheet.resize((1024,192),Image.Resampling.NEAREST).save(PACK/'previews/landscape/trees.png')
 print('Exported 2048 regional tiles and eight tree silhouettes.')
if __name__=='__main__':main()
