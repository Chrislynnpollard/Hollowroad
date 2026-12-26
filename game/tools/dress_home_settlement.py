#!/usr/bin/env python3
"""Apply the T0 art-direction layer without copying its yard into the ring."""
import json
from pathlib import Path

LAYOUT = Path(__file__).resolve().parents[1] / "assets/woodland/maps/home_settlement.json"
from world_builder_data import apply_encounter_overrides, apply_prop_overrides, apply_tile_overrides


def inside(x, y, polygon):
    odd = False
    for (ax, ay), (bx, by) in zip(polygon, polygon[1:] + polygon[:1]):
        if (ay > y) != (by > y) and x < (bx-ax) * (y-ay) / (by-ay) + ax:
            odd = not odd
    return odd


def path_cells(points):
    for (ax, ay), (bx, by) in zip(points, points[1:]):
        if ax != bx and ay != by:
            raise ValueError("paths must use orthogonal tile segments")
        for y in range(min(ay, by), max(ay, by) + 1):
            for x in range(min(ax, bx), max(ax, bx) + 1):
                yield x, y


def dress_home(world):
    layout = json.loads(LAYOUT.read_text())
    tiles = world["tile_ids"]
    # Retire the redundant cross-yard lane; the cabin spur now ends beside
    # the flock, while the workbench path joins the eastern through-route.
    for x, y in layout["remove_roads"]:
        tiles[y*48+x] = 20
    for clearing in layout["clearings"]:
        for y in range(48):
            for x in range(48):
                i = y * 48 + x
                if not 4 <= tiles[i] < 20 and inside(x+.5, y+.5, clearing["polygon"]):
                    edge = any(not inside(x+.5+dx, y+.5+dy, clearing["polygon"])
                               for dx, dy in ((0,-1),(1,0),(0,1),(-1,0)))
                    # Existing grass-flecked dirt softens the rim of the yard;
                    # the center stays plain, readable walking ground.
                    tiles[i] = (22 if clearing["ground"] == 20 else 1) if edge else clearing["ground"]
    for path in layout["worn_paths"]:
        for x, y in path_cells(path):
            if not 4 <= tiles[y*48+x] < 20:
                tiles[y*48+x] = 20
    roads = {(i % 48, i // 48) for i, tile in enumerate(tiles) if 4 <= tile < 20}
    for path in layout["road_paths"]:
        roads.update(path_cells(path))
    for x, y in roads:
        mask = sum(bit for dx, dy, bit in ((0,-1,1),(1,0,2),(0,1,4),(-1,0,8))
                   if (x+dx, y+dy) in roads)
        if y in (0,47): mask |= 1 if y == 0 else 4
        if x in (0,47): mask |= 8 if x == 0 else 2
        tiles[y*48+x] = 4 + mask
    apply_prop_overrides(world, layout)
    apply_encounter_overrides(world, layout)
    apply_tile_overrides(world, layout)
    from dress_starting_forests import compose_forest
    from dress_tier1 import ASSETS, clear_routes
    compose_forest(world, layout)
    for _ in range(6):
        before = [(p["x"],p["y"]) for p in world["objects"]]
        clear_routes(world)
        if before == [(p["x"],p["y"]) for p in world["objects"]]: break
    else: raise ValueError("home forest approaches did not settle")
    props = {prop["id"]: prop for prop in world["objects"]}
    for slot in layout["normal_tree_slots"]:
        prop = props[slot]
        old = prop["asset"]
        if prop.get("disabled") or old not in ("fir_dense", "fir_dense_a", "fir_dense_b"):
            raise ValueError(f"{slot}: expected an active dense fir")
        new = "tree_dead" + old[len("fir_dense"):]
        if (ASSETS[old]["pivot"], ASSETS[old]["collision"]) != (ASSETS[new]["pivot"], ASSETS[new]["collision"]):
            raise ValueError(f"{slot}: replacement changes tree collision")
        prop["asset"] = new
    world["notes"] += " T0 settlement: open work yard, orchard, and broken-fence chicken run."
