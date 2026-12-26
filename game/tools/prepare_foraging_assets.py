#!/usr/bin/env python3
"""Export palette-locked herb and flint inventory/node sprites."""
import json
from pathlib import Path
from PIL import Image
ROOT=Path(__file__).resolve().parents[1]; PACK=ROOT/"assets"/"woodland"
source=Image.open(PACK/"source"/"foraging_items_source.png").convert("RGBA")
palette=[tuple(bytes.fromhex(c[1:])) for c in json.loads((PACK/"palette.json").read_text())["colors"]]
manifest=json.loads((PACK/"assets.json").read_text()); index=json.loads((PACK/"rgb565"/"index.json").read_text())
preview=Image.new("RGBA",(48,16),palette[36]+(255,))
for column,name in enumerate(("foraged_herbs","flint_shards")):
 cell=source.crop((column*source.width//2,0,(column+1)*source.width//2,source.height)); bounds=cell.getchannel("A").point(lambda a:255 if a>=48 else 0).getbbox(); crop=cell.crop(bounds)
 crop.thumbnail((14,14),Image.Resampling.NEAREST); canvas=Image.new("RGBA",(16,16)); canvas.alpha_composite(crop,((16-crop.width)//2,15-crop.height))
 ids=[]
 for r,g,b,a in canvas.getdata(): ids.append(0 if a<72 else min(range(1,64),key=lambda i:(r-palette[i][0])**2+(g-palette[i][1])**2+(b-palette[i][2])**2))
 native=Image.new("RGBA",(16,16)); native.putdata([palette[i]+(255 if i else 0,) for i in ids]); native.save(PACK/"sprites"/f"{name}.png")
 (PACK/"rgb565"/f"{name}.idx8").write_bytes(bytes(ids)); manifest["assets"][name]={"file":f"sprites/{name}.png","size":[16,16],"pivot":[8,14],"kind":"item"}
 index["assets"][name]={"file":f"{name}.idx8","width":16,"height":16,"bytes":256}; preview.alpha_composite(native,(column*16,0))

# Derive the carried material icon from the authored map prop so the harvested
# shard reads as part of the same stone while retaining a compact item shape.
stone=Image.open(PACK/"sprites"/"rune_stone_moss.png").convert("RGBA")
crop=stone.crop((6,4,26,29)); crop.thumbnail((14,14),Image.Resampling.NEAREST)
canvas=Image.new("RGBA",(16,16)); canvas.alpha_composite(crop,((16-crop.width)//2,15-crop.height))
ids=[]
for r,g,b,a in canvas.getdata(): ids.append(0 if a<72 else min(range(1,64),key=lambda i:(r-palette[i][0])**2+(g-palette[i][1])**2+(b-palette[i][2])**2))
native=Image.new("RGBA",(16,16)); native.putdata([palette[i]+(255 if i else 0,) for i in ids]); native.save(PACK/"sprites"/"runestone.png")
(PACK/"rgb565"/"runestone.idx8").write_bytes(bytes(ids)); manifest["assets"]["runestone"]={"file":"sprites/runestone.png","size":[16,16],"pivot":[8,14],"kind":"item"}
index["assets"]["runestone"]={"file":"runestone.idx8","width":16,"height":16,"bytes":256}; preview.alpha_composite(native,(32,0))
(PACK/"assets.json").write_text(json.dumps(manifest,indent=2)+"\n"); (PACK/"rgb565"/"index.json").write_text(json.dumps(index,indent=2)+"\n")
preview.resize((256,128),Image.Resampling.NEAREST).save(PACK/"previews"/"foraging_items_8x.png")
print("Exported herbs, flint, and runestone foraging assets.")
