#!/usr/bin/env python3
"""Export cave entrance, terrain, harvestable, and prop assets."""
import json
from pathlib import Path
from PIL import Image

ROOT=Path(__file__).resolve().parents[1]; PACK=ROOT/"assets"/"woodland"
source=Image.open(PACK/"source"/"cave_tunnel_source.png").convert("RGBA")
palette=[tuple(bytes.fromhex(c[1:])) for c in json.loads((PACK/"palette.json").read_text())["colors"]]
manifest=json.loads((PACK/"assets.json").read_text()); index=json.loads((PACK/"rgb565"/"index.json").read_text())
specs=(
 ("cave_entrance",0,0,(48,48),(24,46),"entrance"),
 ("cave_wall",1,0,(16,16),(0,0),"tile"),
 ("cave_floor",2,0,(16,16),(0,0),"tile"),
 ("cave_floor_cracked",3,0,(16,16),(0,0),"tile"),
 ("cave_mushrooms",0,1,(16,16),(8,14),"item"),
 ("cave_stalagmites",1,1,(24,24),(12,22),"prop"),
 ("cave_crystals",2,1,(24,24),(12,22),"prop"),
 ("cave_pool",3,1,(32,24),(16,22),"prop"),
)
preview=Image.new("RGBA",(4*48,2*56),palette[36]+(255,))
for name,col,row,size,pivot,kind in specs:
 row_edges=(0,530,source.height)
 cell=source.crop((col*source.width//4,row_edges[row],(col+1)*source.width//4,row_edges[row+1]))
 bounds=cell.getchannel("A").point(lambda a:255 if a>=48 else 0).getbbox()
 crop=cell.crop(bounds)
 if kind=="tile": crop=crop.resize(size,Image.Resampling.NEAREST); canvas=Image.new("RGBA",size); canvas.alpha_composite(crop)
 else:
  crop.thumbnail((size[0]-2,size[1]-2),Image.Resampling.NEAREST); canvas=Image.new("RGBA",size)
  canvas.alpha_composite(crop,((size[0]-crop.width)//2,size[1]-1-crop.height))
 ids=[]
 for r,g,b,a in canvas.getdata():
  ids.append(0 if a<72 else min(range(1,64),key=lambda i:(r-palette[i][0])**2+(g-palette[i][1])**2+(b-palette[i][2])**2))
 # Cave terrain must be opaque so the framebuffer never shows through tile seams.
 if kind=="tile":
  fallback=39 if name=="cave_wall" else 31
  ids=[value or fallback for value in ids]
 native=Image.new("RGBA",size); native.putdata([palette[i]+(255 if i else 0,) for i in ids])
 native.save(PACK/"sprites"/f"{name}.png"); (PACK/"rgb565"/f"{name}.idx8").write_bytes(bytes(ids))
 manifest["assets"][name]={"file":f"sprites/{name}.png","size":list(size),"pivot":list(pivot),"kind":kind,"region":"cave"}
 index["assets"][name]={"file":f"{name}.idx8","width":size[0],"height":size[1],"bytes":len(ids)}
 preview.alpha_composite(native,(col*48+(48-size[0])//2,row*56+55-size[1]))
# Up/down ladder transitions remain separate so their surrounding floors stay correct.
ladder_sheet=Image.open(PACK/"source"/"ladder_transitions_source.png").convert("RGBA")
ladder_preview=Image.new("RGBA",(48,24),palette[36]+(255,))
for column,(name,region) in enumerate((("cave_ladder_up","cave"),("cabin_ladder_down","shop"))):
 ladder=ladder_sheet.crop((column*ladder_sheet.width//2,0,(column+1)*ladder_sheet.width//2,ladder_sheet.height))
 bounds=ladder.getchannel("A").point(lambda a:255 if a>=48 else 0).getbbox(); ladder=ladder.crop(bounds)
 ladder.thumbnail((22,22),Image.Resampling.NEAREST); canvas=Image.new("RGBA",(24,24)); canvas.alpha_composite(ladder,((24-ladder.width)//2,23-ladder.height))
 ids=[]
 for r,g,b,a in canvas.getdata(): ids.append(0 if a<72 else min(range(1,64),key=lambda i:(r-palette[i][0])**2+(g-palette[i][1])**2+(b-palette[i][2])**2))
 native=Image.new("RGBA",(24,24)); native.putdata([palette[i]+(255 if i else 0,) for i in ids]); native.save(PACK/"sprites"/f"{name}.png")
 (PACK/"rgb565"/f"{name}.idx8").write_bytes(bytes(ids)); manifest["assets"][name]={"file":f"sprites/{name}.png","size":[24,24],"pivot":[12,22],"kind":"prop","region":region}
 index["assets"][name]={"file":f"{name}.idx8","width":24,"height":24,"bytes":576}; ladder_preview.alpha_composite(native,(column*24,0))
manifest["assets"].pop("cave_ladder",None); index["assets"].pop("cave_ladder",None)
ladder_preview.resize((384,192),Image.Resampling.NEAREST).save(PACK/"previews"/"ladder_transitions_8x.png")
(PACK/"assets.json").write_text(json.dumps(manifest,indent=2)+"\n"); (PACK/"rgb565"/"index.json").write_text(json.dumps(index,indent=2)+"\n")
preview.save(PACK/"previews"/"cave_assets_native.png"); preview.resize((768,448),Image.Resampling.NEAREST).save(PACK/"previews"/"cave_assets_4x.png")
print("Exported eight cave-area assets and two directional ladder transitions.")
