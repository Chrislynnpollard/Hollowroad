#!/usr/bin/env python3
"""Render the current runtime woodland map from indexed production assets."""
import argparse
import json
import re
import subprocess
import sys
from pathlib import Path
from PIL import Image, ImageDraw
from landscape import compose as compose_landscape, profile as landscape_profile, visual_tree, tile_asset

ROOT = Path(__file__).resolve().parents[1]
PACK = ROOT / "assets" / "woodland"
TIER2 = json.loads((PACK/"maps/tier2_districts.json").read_text())
FRONTIER = json.loads((PACK/"maps/tier3_ring.json").read_text())
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--map", default="woodland_roads", choices=[
    "woodland_roads", "woodland_field", "mosswatch_hollow", "oldwood_approach", "waystone_grove",
    "rootbound_trail", "fernwater_crossing", "bramble_den", "sunward_path",
    "stonebloom_clearing", *TIER2, *FRONTIER, "hollowrest_graveyard",
])
parser.add_argument("--all", action="store_true", help="Render every authored surface and a world/cave atlas")
args = parser.parse_args()
if args.all:
    inner = {
        "mosswatch_hollow": (-1,-1), "oldwood_approach": (0,-1), "waystone_grove": (1,-1),
        "rootbound_trail": (-1,0), "woodland_roads": (0,0), "fernwater_crossing": (1,0),
        "bramble_den": (-1,1), "sunward_path": (0,1), "stonebloom_clearing": (1,1),
    }
    coordinates = {**inner, **{name: tuple(p["chunk"]) for name,p in TIER2.items()},
                   **{name: tuple(p["chunk"]) for name,p in FRONTIER.items()}}
    placements = [(name,x+3,y+3) for name,(x,y) in coordinates.items()]
    atlas = Image.new("RGB", (3072, 2880), "#151c19")
    draw = ImageDraw.Draw(atlas)
    for name, x, y in placements:
        subprocess.run([sys.executable, __file__, "--map", name], check=True)
        filename = "map_expanded" if name == "woodland_roads" else name
        art = Image.open(PACK/"previews"/f"{filename}.png").resize((384,384), Image.Resampling.NEAREST)
        atlas.paste(art, (x*384, y*408+24))
        draw.text((x*384+8, y*408+6), name.replace("_", " "), fill="white")
    subprocess.run([sys.executable, __file__, "--map", "woodland_field"], check=True)
    # Compare the same crop at the same scale, using the undressed field
    # foundation as the before image rather than a stale screenshot.
    comparison = Image.new("RGB", (1152,568), "#151c19")
    labels = ImageDraw.Draw(comparison)
    for x, name, label in ((0, "woodland_field", "Before: field template"),
                           (576, "map_expanded", "After: T0 settlement")):
        crop = Image.open(PACK/"previews"/f"{name}.png").crop((144,160,432,432))
        comparison.paste(crop.resize((576,544), Image.Resampling.NEAREST), (x,24))
        labels.text((x+8,6), label, fill="white")
    comparison.save(PACK/"previews/home_settlement_comparison.png")
    atlas.paste(Image.open(PACK/"previews/gloam_tunnels_map.png").resize((384,384), Image.Resampling.NEAREST), (2688,24))
    draw.text((2696,6), "Gloam Tunnels (underground)", fill="white")
    draw.text((2696,430), "Cave mouth: northeast road", fill="white")
    draw.text((2696,450), "Ladder: cabin cellar", fill="white")
    draw.text((2696,490), "T0: center; T1: eight neighbors", fill="white")
    draw.text((2696,510), "T2: sixteen upland districts", fill="white")
    draw.text((2696,530), "T3: complete authored frontier ring", fill="white")
    # Hollowrest extends the north road beyond the three complete rings.
    subprocess.run([sys.executable,__file__,"--map","hollowrest_graveyard"],check=True)
    expanded=Image.new("RGB",(3072,3288),"#151c19")
    expanded.paste(atlas,(0,408))
    expanded.paste(Image.open(PACK/"previews/hollowrest_graveyard.png").resize((384,384),Image.Resampling.NEAREST),(1152,24))
    ImageDraw.Draw(expanded).text((1160,6),"Hollowrest Graveyard (0,-4)",fill="white")
    expanded.save(PACK/"previews/world_atlas.png")
    ring = atlas.crop((768,816,1920,2040))
    ring.save(PACK/"previews/tier1_ring.png")
    uplands = atlas.crop((384,408,2304,2448))
    uplands.save(PACK/"previews/tier2_ring.png")
    frontier = atlas.crop((0,0,2688,2856))
    frontier.save(PACK/"previews/tier3_ring.png")
    old_uplands = PACK/"previews/tier2_before.png"
    if old_uplands.exists():
        upland_compare = Image.new("RGB", (3840,2064), "#151c19")
        upland_compare.paste(Image.open(old_uplands), (0,24))
        upland_compare.paste(uplands, (1920,24))
        ImageDraw.Draw(upland_compare).text((8,6), "Before: one authored T2 map", fill="white")
        ImageDraw.Draw(upland_compare).text((1928,6), "After: complete authored T2 ring", fill="white")
        upland_compare.save(PACK/"previews/tier2_comparison.png")
    before = PACK/"previews/tier1_before.png"
    if before.exists():
        compare = Image.new("RGB", (2304,1248), "#151c19")
        compare.paste(Image.open(before), (0,24))
        compare.paste(ring, (1920,24))
        labels = ImageDraw.Draw(compare)
        labels.text((8,6), "Before: repeated field layouts", fill="white")
        labels.text((1928,6), "After: T1 districts and four bank stops per map", fill="white")
        compare.save(PACK/"previews/tier1_comparison.png")
    for name in FRONTIER:
        subprocess.run([sys.executable,__file__,"--map",name],check=True)
    print("Rendered world_atlas and frontier districts.")
    sys.exit(0)
world = json.loads((PACK/"maps"/f"{args.map}.json").read_text())
manifest = json.loads((PACK/"assets.json").read_text())["assets"]
index = json.loads((PACK/"rgb565"/"index.json").read_text())["assets"]
palette = [tuple(bytes.fromhex(c[1:])) for c in json.loads((PACK/"palette.json").read_text())["colors"]]
cache = {}

def asset(name):
    if name not in cache:
        meta=index[name]; values=(PACK/"rgb565"/meta["file"]).read_bytes()
        image=Image.new("RGBA",(meta["width"],meta["height"]))
        image.putdata([palette[value]+(255 if value else 0,) for value in values])
        cache[name]=image
    return cache[name]

width,height=world["pixel_size"]
preview=Image.new("RGBA",(width,height))
terrain=world.get("terrain_set","")
tile_prefix = terrain+"_tile" if terrain.startswith("tier3_") else "tier2_tile" if terrain=="tier2_upland" else "tile"
scenery=compose_landscape(world,args.map)
scenic_profile=landscape_profile(args.map)
for offset,tile in enumerate(world["tile_ids"]):
    name=tile_asset(scenic_profile['theme'],scenery[offset],offset%world['width'],offset//world['width'],scenic_profile['seed']) if scenery is not None else f"{tile_prefix}_{tile:02}"
    preview.alpha_composite(asset(name),((offset%world["width"])*16,(offset//world["width"])*16))
objects = [o for o in world["objects"] if not o.get("disabled")]
if args.map == "oldwood_approach":
    camp = json.loads((PACK/"maps/logging_camp.json").read_text())
    objects.append({"asset":"shop_crate", "x":camp["cache"][0], "y":camp["cache"][1]})
for item in sorted(objects,key=lambda obj:obj["y"]):
    name=visual_tree(item["asset"],item["x"],item["y"],scenic_profile["seed"]) if scenic_profile else item["asset"]
    pivot=manifest[name]["pivot"]
    preview.alpha_composite(asset(name),(item["x"]-pivot[0],item["y"]-pivot[1]))
if args.map == "oldwood_approach":
    x,y=camp["cache"]
    ImageDraw.Draw(preview).rectangle((x-1,y-9,x,y-7),fill="#eed28b")
# Bank tables and this preview share the map JSON bank_chests metadata.
world_header=(ROOT/"src"/"world.h").read_text()
for x,y in ([] if world.get("bank_building") else world["bank_chests"]):
    pivot=manifest["bank_chest_closed"]["pivot"]
    preview.alpha_composite(asset("bank_chest_closed"),(x-pivot[0],y-pivot[1]))
# Include the workbench too; omitting runtime facilities hid visual crowding.
station = re.search(r"craftingStation\s*=\s*\{(\d+),\s*(\d+)", world_header)
x, y = map(int, station.groups())
pivot = manifest["crafting_station"]["pivot"]
preview.alpha_composite(asset("crafting_station"), (x-pivot[0], y-pivot[1]))
# The cave entrance is a runtime transition object, like the bank chests.
pivot=manifest["cave_entrance"]["pivot"]
preview.alpha_composite(asset("cave_entrance"),(704-pivot[0],42-pivot[1]))
output_name = "map_expanded" if args.map == "woodland_roads" else args.map
preview.convert("RGB").save(PACK/"previews"/f"{output_name}.png")
if args.map == "woodland_roads":
    preview.crop((512,0,768,256)).convert("RGB").save(PACK/"previews"/"gloamwood_map.png")
print(f"Rendered {output_name}.")
