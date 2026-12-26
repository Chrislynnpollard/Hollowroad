#!/usr/bin/env python3
"""Validate map generation, dimensions, assets, and collision coverage."""
import json
from tidy_world_layout import tidy
from dress_home_settlement import dress_home
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
PACK = ROOT / "assets" / "woodland"
MAPS = PACK / "maps"
world = json.loads((MAPS / "woodland_roads.json").read_text())
base = json.loads((MAPS / "base_woodland_32.json").read_text())
manifest = json.loads((PACK / "assets.json").read_text())["assets"]
index = json.loads((PACK / "rgb565" / "index.json").read_text())["assets"]
palette = [tuple(bytes.fromhex(c[1:])) for c in json.loads((PACK / "palette.json").read_text())["colors"]]
collisions = json.loads((MAPS / "collisions.json").read_text())

assert world["width"] == world["height"] == 48 and world["pixel_size"] == [768, 768]
tiles = (MAPS / "woodland_roads.tiles.bin").read_bytes()
assert len(tiles) == 48 * 48 and list(tiles) == world["tile_ids"] and max(tiles) < 24
expected = json.loads((MAPS / "woodland_field.json").read_text())
tidy(expected)
dress_home(expected)
assert expected == world, "home JSON is stale; run tidy_world_layout.py"
assert {o["id"] for o in world["objects"] if manifest[o["asset"]].get("collision")} == {s["object"] for s in collisions["shapes"]}
assert all(0 <= o["x"] < 768 and 0 <= o["y"] < 768 for o in world["objects"])

names = ("birch_sapling", "mushroom_patch", "rune_stone_moss", "fern_patch", "twisted_roots", "woodland_pond")
for name in names:
    meta, binary = manifest[name], index[name]
    image = Image.open(PACK / meta["file"]).convert("RGBA")
    values = (PACK / "rgb565" / binary["file"]).read_bytes()
    assert list(image.size) == meta["size"] == [binary["width"], binary["height"]]
    assert len(values) == image.width * image.height == binary["bytes"] and max(values) < 64
    for pixel, value in zip(image.getdata(), values):
        assert pixel == palette[value] + (255 if value else 0,)

print("PASS: 48x48 map, authored settlement, prop collisions, and six exact palette-locked props.")
