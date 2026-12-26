#!/usr/bin/env python3
"""Apply shared route dressing, then rebuild the home map's derived files.

woodland_field.json is the shared editable source; home_settlement.json adds
the T0-only art layer. Run before the ring builders and header generator.
"""
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PACK = ROOT / "assets/woodland"


def tidy(world):
    roads = {(i % 48, i // 48) for i, tile in enumerate(world["tile_ids"]) if 4 <= tile < 20}
    # Opposite mouths now share a world axis, so adjacent chunks join without
    # a sideways teleport. Keep the existing perimeter and interior trails.
    roads.difference_update((38, y) for y in range(45, 48))
    roads.difference_update((x, 37) for x in range(4))
    roads.update((17, y) for y in range(44, 48))
    roads.update((x, 10) for x in range(5))
    # A short spur makes the eastern bank a destination rather than a chest
    # hidden behind trees; the cave door already fronts the northern circuit.
    roads.update((x, 14) for x in (34, 35))
    for i, tile in enumerate(world["tile_ids"]):
        x, y = i % 48, i // 48
        if (x, y) in roads:
            mask = sum(bit for dx, dy, bit in ((0,-1,1),(1,0,2),(0,1,4),(-1,0,8))
                       if (x+dx, y+dy) in roads)
            # Continue the texture right to the edge, rather than ending in a
            # grass cap at every inter-chunk seam.
            if y in (0, 47): mask |= 1 if y == 0 else 4
            if x in (0, 47): mask |= 8 if x == 0 else 2
            world["tile_ids"][i] = 4 + mask
        elif 4 <= tile < 20:
            world["tile_ids"][i] = (x + y) % 4
    placements = {
        # Keep trunks off the new border lanes and southern bank pad. Open
        # the western runestone's existing southern interaction point.
        "prop_187": (24, 192), "prop_284": (248, 741),
        "prop_272": (592, 672), "prop_299": (112, 578),
    }
    for obj in world["objects"]:
        if obj["id"] in placements:
            obj["x"], obj["y"] = placements[obj["id"]]


def write_home(world):
    maps = PACK / "maps"
    (maps / "woodland_roads.json").write_text(json.dumps(world, indent=2) + "\n")
    (maps / "woodland_roads.tiles.bin").write_bytes(bytes(world["tile_ids"]))
    assets = json.loads((PACK / "assets.json").read_text())["assets"]
    shapes = []
    for obj in world["objects"]:
        if obj.get("disabled"): continue
        meta = assets[obj["asset"]]
        shape = meta.get("collision")
        if not shape: continue
        ox, oy = obj["x"]-meta["pivot"][0], obj["y"]-meta["pivot"][1]
        item = {"object": obj["id"], "shape": shape["shape"]}
        if shape["shape"] == "ellipse":
            x, y = shape["center"]
            item.update(center=[ox+x, oy+y], radii=shape["radii"])
        else:
            x, y, w, h = shape["rect"]
            item["rect"] = [ox+x, oy+y, w, h]
        shapes.append(item)
    (maps / "collisions.json").write_text(json.dumps({"world_bounds": [0,0,768,768], "shapes": shapes}, indent=2) + "\n")
    path = maps / "woodland_roads.tmj"
    tiled = json.loads(path.read_text())
    for layer in tiled["layers"]:
        if layer["name"] == "Ground": layer["data"] = [i+1 for i in world["tile_ids"]]
        if layer["name"] == "Props":
            for point, obj in zip(layer["objects"], world["objects"]):
                point.update(x=obj["x"], y=obj["y"], name=obj["asset"], visible=not obj.get("disabled", False))
                for prop in point.get("properties", []):
                    if prop["name"] == "asset": prop["value"] = obj["asset"]
    path.write_text(json.dumps(tiled, indent=2) + "\n")


if __name__ == "__main__":
    from dress_home_settlement import dress_home
    world = json.loads((PACK / "maps/woodland_field.json").read_text())
    tidy(world)
    dress_home(world)
    write_home(world)
