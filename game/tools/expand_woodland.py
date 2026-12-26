#!/usr/bin/env python3
"""Expand the original woodland on every side and add palette-locked prop variety."""
from __future__ import annotations

import json
import math
import random
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
PACK = ROOT / "assets" / "woodland"
MAPS = PACK / "maps"
SOURCE = PACK / "source" / "woodland_variety_source.png"
BASE_JSON = MAPS / "base_woodland_32.json"
BASE_TILES = MAPS / "base_woodland_32.tiles.bin"
OFFSET_TILES = 8
OFFSET = OFFSET_TILES * 16
SIZE = 48

NEW_ASSETS = {
    "birch_sapling": ((0, 0, 512, 512), (32, 48), (16, 46), {"shape": "ellipse", "center": [16, 42], "radii": [5, 4]}),
    "mushroom_patch": ((512, 0, 1024, 512), (24, 20), (12, 18), {"shape": "ellipse", "center": [12, 15], "radii": [9, 4]}),
    "rune_stone_moss": ((1024, 0, 1536, 512), (32, 40), (16, 38), {"shape": "ellipse", "center": [16, 34], "radii": [10, 5]}),
    "fern_patch": ((0, 512, 512, 1024), (32, 24), (16, 22), {"shape": "ellipse", "center": [16, 18], "radii": [12, 4]}),
    "twisted_roots": ((512, 512, 1024, 1024), (40, 24), (20, 22), {"shape": "ellipse", "center": [20, 18], "radii": [17, 4]}),
    "woodland_pond": ((1024, 512, 1536, 1024), (40, 24), (20, 22), {"shape": "ellipse", "center": [20, 15], "radii": [18, 9]}),
}


def write_json(path: Path, value: object) -> None:
    path.write_text(json.dumps(value, indent=2) + "\n")


def export_assets() -> None:
    source = Image.open(SOURCE).convert("RGBA")
    manifest = json.loads((PACK / "assets.json").read_text())
    index = json.loads((PACK / "rgb565" / "index.json").read_text())
    palette = [tuple(bytes.fromhex(c[1:])) for c in json.loads((PACK / "palette.json").read_text())["colors"]]
    preview = Image.new("RGBA", (192, 64), palette[36] + (255,))

    for number, (name, (cell, size, pivot, collision)) in enumerate(NEW_ASSETS.items()):
        crop = source.crop(cell)
        alpha = crop.getchannel("A")
        mask = alpha.point(lambda a: 255 if a >= 48 else 0)
        bounds = mask.getbbox()
        if not bounds:
            raise ValueError(f"no visible pixels for {name}")
        crop = crop.crop(bounds)
        crop.thumbnail((size[0] - 2, size[1] - 2), Image.Resampling.NEAREST)
        canvas = Image.new("RGBA", size)
        canvas.alpha_composite(crop, ((size[0] - crop.width) // 2, size[1] - crop.height))

        ids = []
        for r, g, b, a in canvas.getdata():
            if a < 72:
                ids.append(0)
            else:
                ids.append(min(range(1, 64), key=lambda i: sum((v-c) ** 2 for v, c in zip((r, g, b), palette[i]))))
        native = Image.new("RGBA", size)
        native.putdata([palette[i] + (255 if i else 0,) for i in ids])
        (PACK / "sprites").mkdir(exist_ok=True)
        native.save(PACK / "sprites" / f"{name}.png")
        payload = bytes(ids)
        (PACK / "rgb565" / f"{name}.idx8").write_bytes(payload)
        manifest["assets"][name] = {
            "file": f"sprites/{name}.png", "size": list(size), "pivot": list(pivot),
            "collision": collision, "kind": "prop", "sort_mode": "foot_y",
        }
        index["assets"][name] = {"file": f"{name}.idx8", "width": size[0], "height": size[1], "bytes": len(payload)}
        preview.alpha_composite(native, (number * 32 + (32-size[0])//2, 64-size[1]))

    write_json(PACK / "assets.json", manifest)
    write_json(PACK / "rgb565" / "index.json", index)
    (PACK / "previews").mkdir(exist_ok=True)
    preview.save(PACK / "previews" / "woodland_variety_native.png")
    preview.resize((768, 256), Image.Resampling.NEAREST).save(PACK / "previews" / "woodland_variety_4x.png")


def road_mask(roads: set[tuple[int, int]], x: int, y: int) -> int:
    return sum(bit for dx, dy, bit in ((0,-1,1),(1,0,2),(0,1,4),(-1,0,8)) if (x+dx, y+dy) in roads)


def add_path(roads: set[tuple[int, int]], points: list[tuple[int, int]]) -> None:
    for (x1, y1), (x2, y2) in zip(points, points[1:]):
        if x1 != x2 and y1 != y2:
            raise ValueError("roads must be orthogonal")
        for y in range(min(y1, y2), max(y1, y2) + 1):
            for x in range(min(x1, x2), max(x1, x2) + 1):
                roads.add((x, y))


def expand_map() -> None:
    current = json.loads((MAPS / "woodland_roads.json").read_text())
    if not BASE_JSON.exists():
        if current["width"] != 32:
            raise ValueError("base map missing and current map is not 32x32")
        write_json(BASE_JSON, current)
        BASE_TILES.write_bytes((MAPS / "woodland_roads.tiles.bin").read_bytes())
    base = json.loads(BASE_JSON.read_text())
    base_ids = list(BASE_TILES.read_bytes())
    rng = random.Random(481516)
    ids = [rng.choices((0, 1, 2, 20, 21), (58, 18, 8, 10, 6))[0] for _ in range(SIZE * SIZE)]
    roads: set[tuple[int, int]] = set()

    for y in range(32):
        for x in range(32):
            tile = base_ids[y * 32 + x]
            ids[(y + OFFSET_TILES) * SIZE + x + OFFSET_TILES] = tile
            if 4 <= tile < 20:
                roads.add((x + OFFSET_TILES, y + OFFSET_TILES))

    # Four exits from the preserved district plus a broad perimeter circuit.
    add_path(roads, [(24, 39), (24, 44), (38, 44), (38, 47)])
    add_path(roads, [(39, 26), (44, 26), (44, 10), (47, 10)])
    add_path(roads, [(33, 10), (33, 4), (17, 4), (17, 0)])
    add_path(roads, [(9, 25), (4, 25), (4, 37), (0, 37)])
    add_path(roads, [(4, 4), (44, 4), (44, 44), (4, 44), (4, 4)])
    for x, y in roads:
        ids[y * SIZE + x] = 4 + road_mask(roads, x, y)

    objects = []
    for old in base["objects"]:
        item = dict(old)
        item["x"] += OFFSET
        item["y"] += OFFSET
        objects.append(item)

    def near_road(x: int, y: int, margin: float = 29) -> bool:
        return min(math.hypot(x-(tx*16+8), y-(ty*16+8)) for tx, ty in roads) < margin

    names = ("fir_dense", "fir_sparse", "tree_dead", "boulder_moss", "thorn_bush",
             "birch_sapling", "mushroom_patch", "rune_stone_moss", "fern_patch", "twisted_roots")
    weights = (38, 16, 5, 6, 5, 7, 5, 2, 10, 6)
    for y in range(18, SIZE*16-8, 22):
        for x in range(14, SIZE*16-8, 23):
            if OFFSET-8 < x < OFFSET+520 and OFFSET-8 < y < OFFSET+520:
                continue
            xx, yy = x+rng.randint(-5,5), y+rng.randint(-4,4)
            if near_road(xx, yy) or rng.random() < .22:
                continue
            if any(math.hypot(xx-o["x"], yy-o["y"]) < 22 for o in objects):
                continue
            objects.append({"id": "", "asset": rng.choices(names, weights)[0], "x": xx, "y": yy})

    # Hand-placed landmarks and ponds create recognizable outer districts.
    additions = [
        ("woodland_pond", 112, 104, "northwest_pond"), ("rune_stone_moss", 584, 112, "north_rune"),
        ("campfire_cold", 674, 286, "east_camp"), ("woodland_pond", 650, 610, "southeast_pond"),
        ("rune_stone_moss", 112, 594, "west_rune"), ("campfire_cold", 338, 704, "south_camp"),
    ]
    for asset, x, y, landmark in additions:
        objects.append({"id": "", "asset": asset, "x": x, "y": y, "landmark": landmark})
    for number, item in enumerate(objects):
        item["id"] = f"prop_{number:03}"

    # Keep fixtures beside the weighted road cells, leaving a full actor-width
    # lane and a walkable interaction point in front of each one.
    road_clear_placements = {
        "prop_000": (264, 239),  # ruined cabin
        "prop_002": (406, 327),  # fork sign
        "prop_003": (507, 406),  # east sign
        "prop_005": (522, 207),  # stump
        "prop_007": (548, 519),  # far camp
        "prop_300": (338, 696),  # south camp
    }
    for item in objects:
        if item["id"] in road_clear_placements:
            item["x"], item["y"] = road_clear_placements[item["id"]]

    encounters = [{**e, "x": e["x"]+OFFSET, "y": e["y"]+OFFSET} for e in base["encounter_markers"]]
    encounters += [
        {"id":"rat_west_loop","enemy":"wood_rat","x":72,"y":360,"max_alive":1,"activation_radius":34,"leash_radius":48},
        {"id":"rat_north_loop","enemy":"wood_rat","x":280,"y":72,"max_alive":1,"activation_radius":34,"leash_radius":48},
        {"id":"rat_east_loop","enemy":"wood_rat","x":696,"y":168,"max_alive":1,"activation_radius":34,"leash_radius":48},
        {"id":"rat_south_loop","enemy":"wood_rat","x":504,"y":712,"max_alive":1,"activation_radius":34,"leash_radius":48},
        {"id":"grizzly_boss","enemy":"great_grizzly","x":584,"y":72,"max_alive":1,"activation_radius":52,"leash_radius":96},
    ]
    quiet = [{**z, "x": z["x"]+OFFSET, "y": z["y"]+OFFSET} for z in base["quiet_zones"]]
    quiet += [{"x":674,"y":286,"radius":34},{"x":338,"y":704,"radius":34}]
    world = {
        **base, "version": 2, "width": SIZE, "height": SIZE, "pixel_size": [SIZE*16, SIZE*16],
        "tile_ids": ids, "objects": objects,
        "spawn": {"x": base["spawn"]["x"]+OFFSET, "y": base["spawn"]["y"]+OFFSET},
        "encounter_markers": encounters, "quiet_zones": quiet,
        "notes": "Expanded around the preserved v1 district. Runtime uses weighted road navigation and base-only prop collisions.",
    }
    write_json(MAPS / "woodland_roads.json", world)
    (MAPS / "woodland_roads.tiles.bin").write_bytes(bytes(ids))

    manifest = json.loads((PACK / "assets.json").read_text())["assets"]
    collisions = []
    for item in objects:
        asset = manifest[item["asset"]]
        shape = asset.get("collision")
        if not shape:
            continue
        ox, oy = item["x"]-asset["pivot"][0], item["y"]-asset["pivot"][1]
        if shape["shape"] == "rect":
            x, y, w, h = shape["rect"]
            collisions.append({"object":item["id"],"shape":"rect","rect":[ox+x,oy+y,w,h]})
        else:
            x, y = shape["center"]
            collisions.append({"object":item["id"],"shape":"ellipse","center":[ox+x,oy+y],"radii":shape["radii"]})
    write_json(MAPS / "collisions.json", {"world_bounds":[0,0,SIZE*16,SIZE*16],"shapes":collisions})

    tiled = json.loads((MAPS / "woodland_roads.tmj").read_text())
    tiled.update({"width":SIZE,"height":SIZE})
    ground = next(layer for layer in tiled["layers"] if layer["name"] == "Ground")
    ground.update({"width":SIZE,"height":SIZE,"data":[i+1 for i in ids]})
    props = next(layer for layer in tiled["layers"] if layer["name"] == "Props")
    props["objects"] = [
        {"id":i+1,"name":o["asset"],"type":"prop","point":True,"x":o["x"],"y":o["y"],
         "properties":[{"name":"asset","type":"string","value":o["asset"]}]}
        for i, o in enumerate(objects)
    ]
    encounter_layer = next(layer for layer in tiled["layers"] if layer["name"] == "Encounters")
    encounter_layer["objects"] = [
        {"id":len(objects)+i+1,"name":e["id"],"type":"encounter","point":True,"x":e["x"],"y":e["y"],
         "properties":[{"name":"enemy","type":"string","value":e["enemy"]}]}
        for i, e in enumerate(encounters)
    ]
    tiled["properties"] = [{"name":"runtimeMap","type":"file","value":"woodland_roads.json"}]
    write_json(MAPS / "woodland_roads.tmj", tiled)

    palette = [tuple(bytes.fromhex(c[1:])) for c in json.loads((PACK / "palette.json").read_text())["colors"]]
    asset_index = json.loads((PACK / "rgb565" / "index.json").read_text())["assets"]
    cache = {}
    def load_asset(name: str) -> Image.Image:
        if name not in cache:
            meta = asset_index[name]
            values = (PACK / "rgb565" / meta["file"]).read_bytes()
            image = Image.new("RGBA", (meta["width"], meta["height"]))
            image.putdata([palette[i] + (255 if i else 0,) for i in values])
            cache[name] = image
        return cache[name]
    preview = Image.new("RGBA", (SIZE*16, SIZE*16))
    for i, tile in enumerate(ids):
        preview.alpha_composite(load_asset(f"tile_{tile:02}"), ((i % SIZE)*16, (i // SIZE)*16))
    for item in sorted(objects, key=lambda o: o["y"]):
        meta = manifest[item["asset"]]
        preview.alpha_composite(load_asset(item["asset"]),
                                (item["x"]-meta["pivot"][0], item["y"]-meta["pivot"][1]))
    preview.convert("RGB").save(PACK / "previews" / "map_expanded.png")


def main() -> None:
    export_assets()
    expand_map()
    print("Expanded woodland to 48x48 tiles and exported six native prop assets.")


if __name__ == "__main__":
    main()
