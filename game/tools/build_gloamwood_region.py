#!/usr/bin/env python3
"""Dress the northeast road district as the Gloamwood without moving collisions."""
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MAPS = ROOT / "assets" / "woodland" / "maps"
world_path, tmj_path = MAPS/"woodland_roads.json", MAPS/"woodland_roads.tmj"
world, tmj = json.loads(world_path.read_text()), json.loads(tmj_path.read_text())
tiled_props = next(layer for layer in tmj["layers"] if layer["name"] == "Props")["objects"]
tree_families = {"fir_dense", "fir_sparse", "tree_dead", "birch_sapling"}
changed = 0

for index, (item, tiled) in enumerate(zip(world["objects"], tiled_props)):
    if item["x"] < 512 or item["y"] > 256:
        continue
    base = item["asset"].removesuffix("_a").removesuffix("_b")
    new_name = None
    if base in tree_families:
        new_name = "gloam_blackwood" if base == "tree_dead" else f"gloam_pine_{'abc'[(item['x']+item['y']+index)%3]}"
    elif item["asset"] in {"mushroom_patch", "fern_patch"} and (index % 2 == 0):
        new_name = "gloam_mushrooms"
    if item.get("landmark") == "north_rune":
        new_name = "gloam_waystone"
        item["landmark"] = "gloamwood"
    if not new_name:
        continue
    item["asset"] = new_name
    tiled["name"] = new_name
    for prop in tiled.get("properties", []):
        if prop["name"] == "asset": prop["value"] = new_name
    if item.get("landmark") == "gloamwood":
        landmark = next((prop for prop in tiled.get("properties", []) if prop["name"] == "landmark"), None)
        if landmark: landmark["value"] = "gloamwood"
        else: tiled.setdefault("properties", []).append({"name":"landmark", "type":"string", "value":"gloamwood"})
    changed += 1

world["notes"] += " The northeast road district is the Gloamwood, dressed with region-specific props."
world_path.write_text(json.dumps(world, indent=2)+"\n")
tmj_path.write_text(json.dumps(tmj, indent=2)+"\n")
print(f"Dressed {changed} northeast props for the Gloamwood.")
