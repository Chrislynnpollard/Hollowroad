#!/usr/bin/env python3
"""Build the cave header and previews from authored chamber/corridor JSON."""
import json
from pathlib import Path
from PIL import Image
from cave_data import compile_layout, validate_navigation, render_header

ROOT=Path(__file__).resolve().parents[1]; PACK=ROOT/"assets"/"woodland"; W=H=48
layout=json.loads((PACK/"maps/gloam_tunnels_layout.json").read_text())
assets=json.loads((PACK/"assets.json").read_text())["assets"]
rules=json.loads((PACK/"game_rules.json").read_text())
data=compile_layout(layout,assets,rules=rules)
spawns=json.loads((PACK/"cave_spawns.json").read_text())
placements=json.loads((PACK/"item_placements.json").read_text())
validate_navigation(data,spawns,rules,placements)
tiles=data["tiles"];variants=data["floor_variants"]
mushrooms=data["mushrooms"];flint=data["flint"];props=data["props"]
ladder=layout["ladder"];entrance=layout["entrance"]
(PACK/"maps"/"gloam_tunnels.json").write_text(json.dumps(data,indent=2)+"\n")
out=ROOT/"src"/"cave_map.h"
out.write_text(render_header(data))

palette=[tuple(bytes.fromhex(c[1:])) for c in json.loads((PACK/"palette.json").read_text())["colors"]]
index=json.loads((PACK/"rgb565"/"index.json").read_text())["assets"]
def asset(name):
 meta=index[name]; raw=(PACK/"rgb565"/meta["file"]).read_bytes(); image=Image.new("RGBA",(meta["width"],meta["height"]))
 image.putdata([palette[value]+(255 if value else 0,) for value in raw]); return image
preview=Image.new("RGBA",(W*16,H*16),(0,0,0,255))
floor_art=[asset("cave_floor_plain"),asset("cave_floor_pebbles"),asset("cave_floor_cracks"),asset("cave_floor_damp")]
edge_art=[asset("cave_edge_north"),asset("cave_edge_east"),asset("cave_edge_south"),asset("cave_edge_west")]
directions=((0,-1),(1,0),(0,1),(-1,0))
for y in range(H):
 for x in range(W):
  if not tiles[y*W+x]: continue
  position=(x*16,y*16)
  preview.alpha_composite(floor_art[variants[y*W+x]],position)
  for edge,(dx,dy) in zip(edge_art,directions):
   nx,ny=x+dx,y+dy
   if nx<0 or ny<0 or nx>=W or ny>=H or not tiles[ny*W+nx]: preview.alpha_composite(edge,position)
for name,x,y in props:
 art=asset(name); preview.alpha_composite(art,(x*16+8-art.width//2,y*16+8-art.height+2))
art=asset("cave_mushrooms")
for x,y in mushrooms: preview.alpha_composite(art,(x*16+8-art.width//2,y*16+8-art.height+2))
art=asset("flint_shards")
for x,y in flint: preview.alpha_composite(art,(x*16+8-art.width//2,y*16+8-art.height+2))
art=asset("cave_ladder_up"); preview.alpha_composite(art,(ladder[0]*16+8-art.width//2,ladder[1]*16+8-art.height+2))
preview.convert("RGB").save(PACK/"previews"/"gloam_tunnels_map.png")
print("Built 48x48 winding cave map, header, ladder loop, and preview.")

# Keep the pre-redesign overview as a visual baseline for this art pass.
before_path=PACK/"previews/gloam_tunnels_before.png"
if before_path.exists():
 from PIL import ImageDraw
 comparison=Image.new("RGB",(1536,792),(15,22,20))
 comparison.paste(Image.open(before_path).convert("RGB"),(0,24))
 comparison.paste(preview.convert("RGB"),(768,24))
 labels=ImageDraw.Draw(comparison)
 labels.text((8,6),"Before: rectangular chambers",fill="white")
 labels.text((776,6),"After: grottos, mineral galleries, and open passages",fill="white")
 comparison.save(PACK/"previews/gloam_tunnels_comparison.png")
