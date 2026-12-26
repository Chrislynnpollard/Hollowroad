#!/usr/bin/env python3
"""Build the complete authored T2 upland ring from district JSON and T1 approaches."""
import copy
import json
from build_frontier_maps import dress_existing
from pathlib import Path

from dress_tier1 import clear_routes
from world_builder_data import apply_encounter_overrides, apply_prop_overrides, apply_tile_overrides

ROOT = Path(__file__).resolve().parents[1]
PACK = ROOT / "assets/woodland"
LAYOUTS = PACK / "maps/tier2_districts.json"
FORAGE = {"mushroom_patch", "fern_patch", "gloam_mushrooms", "thorn_bush", "twisted_roots"}


def inward_depth(x, y, chunk):
    distances = []
    if chunk[0] == -2: distances.append(768-x)
    if chunk[0] == 2: distances.append(x)
    if chunk[1] == -2: distances.append(768-y)
    if chunk[1] == 2: distances.append(y)
    return min(distances)


def paint_patch(tiles, patch, seed):
    cx,cy,rx,ry,tile = patch
    for y in range(48):
        for x in range(48):
            if 4 <= tiles[y*48+x] < 20:
                continue
            d = ((x*16+8-cx)/rx)**2 + ((y*16+8-cy)/ry)**2
            if d <= 1:
                # Dense sage art is an accent, avoiding a tiled square grid.
                accent = (x*7+y*11+seed)%7
                if tile == 22:
                    tiles[y*48+x] = 22 if accent == 0 else 1
                elif tile == 23:
                    tiles[y*48+x] = 20 if d > .65 else 23
                else:
                    tiles[y*48+x] = tile


def add_spur(tiles, points):
    roads = {(i%48,i//48) for i,t in enumerate(tiles) if 4 <= t < 20}
    for (ax,ay),(bx,by) in zip(points,points[1:]):
        if ax != bx and ay != by: raise ValueError("upland trails must be orthogonal")
        roads.update((x,y) for y in range(min(ay,by),max(ay,by)+1)
                     for x in range(min(ax,bx),max(ax,bx)+1))
    for x,y in roads:
        mask = sum(bit for dx,dy,bit in ((0,-1,1),(1,0,2),(0,1,4),(-1,0,8))
                   if (x+dx,y+dy) in roads)
        if y in (0,47): mask |= 1 if y == 0 else 4
        if x in (0,47): mask |= 8 if x == 0 else 2
        tiles[y*48+x] = 4+mask


def build_maps():
    profiles = json.loads(LAYOUTS.read_text())
    expected = {(x,y) for x in range(-2,3) for y in range(-2,3) if max(abs(x),abs(y)) == 2}
    if {tuple(p["chunk"]) for p in profiles.values()} != expected or len(profiles) != 16:
        raise ValueError("T2 must cover the sixteen unique second-ring chunks")
    for seed,(name,profile) in enumerate(profiles.items()):
        world = copy.deepcopy(json.loads((PACK/"maps"/(profile["source_map"]+".json")).read_text()))
        chunk = profile["chunk"]
        corner = abs(chunk[0]) == abs(chunk[1]) == 2
        world.update(zone_name=name, chunk=chunk, terrain_set="tier2_upland",
                     district_theme=profile["theme"], open_glades=profile["open_glades"])
        world["notes"] = "Authored T2 upland district; fixed encounter rules, four bank stops, and stable prop slots."
        world["tile_ids"] = [tile if 4 <= tile < 20 else (1 if (i*13+seed)%9 == 0 else 0)
                             for i,tile in enumerate(world["tile_ids"])]
        for patch in profile["patches"]:
            paint_patch(world["tile_ids"],patch,seed)
        for x,y in world["bank_chests"]:
            paint_patch(world["tile_ids"],[x,y+8,40,40,23],seed)
        paint_patch(world["tile_ids"],[280,272,80,64,23],seed)
        if corner: paint_patch(world["tile_ids"],[584,88,80,64,21],seed)
        add_spur(world["tile_ids"],profile["spur"])
        for i,prop in enumerate(world["objects"]):
            depth = inward_depth(prop["x"],prop["y"],chunk)
            asset = prop["asset"]
            if prop.get("landmark") == profile["source_map"]:
                prop["landmark"] = name
            if depth < 160:
                continue
            # A mixed treeline softens the inward edge instead of swapping
            # every tree species at one straight chunk-depth boundary.
            if depth < 320 and (i+seed)%8 >= (depth-128)//24:
                continue
            is_tree = asset.startswith(("fir_","tree_dead","gloam_pine","birch_sapling")) or asset == "gloam_blackwood"
            if is_tree:
                if profile["theme"] in ("dry_meadow","herb_heath","windpine_ridge") and i%7 == 0 and depth > 320:
                    prop["asset"] = "boulder_moss"
                else:
                    prop["asset"] = "windpine" if (i+seed)%10 < profile["windpine_share"] else "slate_oak"
            elif asset in FORAGE:
                prop["asset"] = "upland_herbs"
            elif asset in ("rune_stone_moss","gloam_waystone"):
                prop["asset"] = "tier2_runestone"
        if profile["theme"] != "spring_hollow":
            world["objects"][295]["asset"] = "boulder_moss"
            world["objects"][298]["asset"] = "tier2_runestone"
        apply_prop_overrides(world, profile)
        for i,encounter in enumerate(world["encounter_markers"]):
            boss = corner and i == 7
            encounter["enemy"] = "great_grizzly" if boss else "wood_rat"
            depth = inward_depth(encounter["x"],encounter["y"],chunk)
            encounter["level_bonus"] = 10 if boss else 10+min(2,depth//256)
        apply_encounter_overrides(world, profile)
        apply_tile_overrides(world, profile)
        for _ in range(8):
            before = [(p["x"],p["y"]) for p in world["objects"]]
            clear_routes(world, tree_access=True)
            if before == [(p["x"],p["y"]) for p in world["objects"]]: break
        else: raise ValueError(f"{name}: resource approaches did not settle")
        if len(world["tile_ids"]) != 2304 or any(t < 0 or t >= 24 for t in world["tile_ids"]):
            raise ValueError(f"{name}: invalid T2 terrain")
        dress_existing(world,name)
        apply_encounter_overrides(world, profile)
        (PACK/"maps"/(name+".json")).write_text(json.dumps(world,indent=2)+"\n")
        print(f"Built {name} at {tuple(chunk)}.")


if __name__ == "__main__":
    build_maps()
