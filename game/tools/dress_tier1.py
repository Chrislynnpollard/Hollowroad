#!/usr/bin/env python3
"""Compose authored T1 districts and keep their travel/facility pads open.

This is asset placement geometry; gameplay navigation remains in world.h.
"""
import json
from pathlib import Path

PACK = Path(__file__).resolve().parents[1] / "assets/woodland"
ASSETS = json.loads((PACK / "assets.json").read_text())["assets"]
from world_builder_data import apply_encounter_overrides, apply_prop_overrides, apply_tile_overrides


def bounds(prop, margin=4):
    if prop.get("disabled"):
        return None
    meta = ASSETS[prop["asset"]]
    shape = meta.get("collision")
    if not shape:
        return None
    ox, oy = prop["x"]-meta["pivot"][0], prop["y"]-meta["pivot"][1]
    if shape["shape"] == "rect":
        x, y, w, h = shape["rect"]
    else:
        cx, cy = shape["center"]
        rx, ry = shape["radii"]
        x, y, w, h = cx-rx, cy-ry, rx*2, ry*2
    return ox+x-margin, oy+y-margin, ox+x+w+margin, oy+y+h+margin


def overlaps(a, b):
    return a and b and a[0] < b[2] and a[2] > b[0] and a[1] < b[3] and a[3] > b[1]


def clear_routes(world, tree_access=False):
    """Move obstructing props to nearby verges, retaining IDs/cache slots."""
    protected = []
    protected.extend(world.get("_discovery_pads", []))
    for i, tile in enumerate(world["tile_ids"]):
        if 4 <= tile < 20:
            x, y = i % 48 * 16, i // 48 * 16
            # The four navigation samples cover an actor-width road spine.
            protected.append((x, y, x+16, y+16))
    for x, y in world["bank_chests"] + [[328,284]]:
        protected.append((x-22,y-26,x+22,y+34))
    protected.extend([(248,248,280,272),(230,305,232,307)])
    for encounter in world["encounter_markers"]:
        x, y = encounter["x"], encounter["y"]
        protected.append((x-9,y-9,x+9,y+9))
    bank_art = [(x-20,y-26,x+20,y+4) for x,y in world["bank_chests"]]
    glades = [(cx-rx*.55,cy-ry*.55,cx+rx*.55,cy+ry*.55)
              for cx,cy,rx,ry,_ in world.get("open_glades", [])]
    def tree(prop):
        return not prop.get("disabled") and (prop["asset"].startswith(("fir_","tree_","gloam_pine","birch_")) or prop["asset"] in ("gloam_blackwood","slate_oak","windpine"))
    def blocked(prop):
        box = bounds(prop)
        if not box: return False
        if any(overlaps(box,area) for area in protected): return True
        if tree(prop):
            meta = ASSETS[prop["asset"]]
            x,y = prop["x"]-meta["pivot"][0],prop["y"]-meta["pivot"][1]
            art = (x,y,x+meta["size"][0],y+meta["size"][1])
            if any(overlaps(box,area) for area in glades) or any(overlaps(art,area) for area in bank_art):
                return True
            if tree_access:
                # Broader upland crowns keep the same small stem collision,
                # but tightly packed stems still need open gathering verges.
                # Reserve two candidate standing points around each trunk.
                neighbors = [bounds(other) for other in world["objects"] if other is not prop]
                neighbors += [(x-16,y-12,x+16,y+8) for x,y in world["bank_chests"]]
                neighbors.append((312,272,344,292))
                open_sides = 0
                for dx,dy in ((0,20),(20,0),(-20,0),(0,-20)):
                    gx,gy = prop["x"]+dx,prop["y"]+dy
                    if 4 <= gx <= 764 and 4 <= gy <= 764 and not any(
                        region and region[0] < gx < region[2] and region[1] < gy < region[3]
                        for region in neighbors):
                        open_sides += 1
                        if open_sides == 2: break
                if open_sides < 2: return True
            return False
        return False
    for prop in world["objects"]:
        if prop.get("disabled"):
            continue
        asset = prop["asset"]
        if asset in ("rune_stone_moss","tier2_runestone"):
            x,y = prop["x"],prop["y"]+30
        elif asset in ("mushroom_patch","fern_patch","gloam_mushrooms","thorn_bush","twisted_roots","upland_herbs","apple_tree"):
            x,y = prop["x"],prop["y"]+(12 if asset == "apple_tree" else 8)
        else:
            continue
        protected.append((x-.25,y-.25,x+.25,y+.25))
    fixed = {"prop_000", "prop_001"}
    for prop in world["objects"]:
        if prop.get("disabled"):
            continue
        box = bounds(prop)
        if not blocked(prop):
            continue
        if prop["id"] in fixed:
            raise ValueError(f"route crosses fixed facility {prop['id']}")
        original_x, original_y = prop["x"], prop["y"]
        found = False
        for radius in range(8,225,8):
            candidates = [(dx,dy) for dx in range(-radius,radius+1,8)
                          for dy in range(-radius,radius+1,8) if max(abs(dx),abs(dy)) == radius]
            candidates.sort(key=lambda p: (p[0]*p[0]+p[1]*p[1], p[1], p[0]))
            for dx, dy in candidates:
                prop["x"], prop["y"] = original_x+dx, original_y+dy
                if not (80 <= prop["x"] <= 688 and 80 <= prop["y"] <= 688):
                    continue
                candidate = bounds(prop)
                if blocked(prop):
                    continue
                if any(other is not prop and overlaps(candidate, bounds(other, 2))
                       for other in world["objects"]):
                    continue
                found = True
                break
            if found:
                break
        if not found:
            raise ValueError(f"no open verge for {prop['id']}")


def ellipse(tiles, cx, cy, rx, ry, ground):
    for y in range(48):
        for x in range(48):
            d = ((x*16+8-cx)/rx)**2 + ((y*16+8-cy)/ry)**2
            if d <= 1:
                if ground == 3:
                    tiles[y*48+x] = 3 if (x*7+y*11)%11 == 0 else 1
                else:
                    tiles[y*48+x] = 22 if ground == 20 and d > .65 else ground


def dress(world, name, corner):
    profile = json.loads((PACK / "maps/tier1_districts.json").read_text())[name]
    field = json.loads((PACK / "maps/woodland_field.json").read_text())
    tiles = field["tile_ids"][:]
    for i, tile in enumerate(tiles):
        x, y = i % 48, i // 48
        if 2 <= x < 46 and 2 <= y < 46 and 4 <= tile < 20:
            tiles[i] = 0
    # Broad connected ground shapes replace the shared field's patchwork.
    forest = profile.get("forest_layout")
    if forest:
        for y in range(2,46):
            for x in range(2,46):
                if not 4 <= tiles[y*48+x] < 20:
                    tiles[y*48+x] = 0
        for clearing in forest["clearings"]:
            ellipse(tiles, *clearing, forest["clearing_ground"])
        for grove in forest["groves"]:
            ellipse(tiles, *grove, 3)
    for patch in profile["patches"]:
        ellipse(tiles, *patch)
    # Facilities have small worn pads; forest floor continues between them.
    for x, y in profile["bank_chests"]:
        ellipse(tiles, x, y+8, 40, 40, 20)
    ellipse(tiles, 280,272, 88,64,20)
    if corner:
        ellipse(tiles, 584,88, 80,64,20)
    roads = {(i%48,i//48) for i,tile in enumerate(tiles) if 4 <= tile < 20}
    for path in profile["roads"]:
        for (ax,ay),(bx,by) in zip(path,path[1:]):
            if ax != bx and ay != by:
                raise ValueError("district routes must use orthogonal segments")
            roads.update((x,y) for y in range(min(ay,by),max(ay,by)+1)
                         for x in range(min(ax,bx),max(ax,bx)+1))
    for x,y in roads:
        mask = sum(bit for dx,dy,bit in ((0,-1,1),(1,0,2),(0,1,4),(-1,0,8))
                   if (x+dx,y+dy) in roads)
        if y in (0,47): mask |= 1 if y == 0 else 4
        if x in (0,47): mask |= 8 if x == 0 else 2
        tiles[y*48+x] = 4+mask
    world["tile_ids"] = tiles
    world["bank_chests"] = profile["bank_chests"]
    world["district_theme"] = profile["theme"]
    world["open_glades"] = profile["patches"][:2] if profile["theme"] in ("logging","water","meadow","stone") else []
    for i,prop in enumerate(world["objects"]):
        # Group growth by district rather than tinting every fifth tree.
        if 80 < prop["x"] < 688 and 80 < prop["y"] < 688:
            if profile["theme"] == "meadow" and prop["asset"].startswith("fir_dense"):
                prop["asset"] = "birch_sapling" if i % 3 == 0 else "fir_sparse"
            elif profile["theme"] in ("bramble","roots") and prop["asset"].startswith("fir_") and i % 3 == 0:
                prop["asset"] = "tree_dead"
            elif profile["theme"] in ("moss","water") and prop["asset"] == "thorn_bush":
                prop["asset"] = "fern_patch"
    world.setdefault("_discovery_pads", []).extend(profile.get("keep_clear", []))
    apply_prop_overrides(world, profile)
    from dress_starting_forests import compose_forest
    compose_forest(world, profile)
    for _ in range(6):
        before = [(p["x"],p["y"]) for p in world["objects"]]
        clear_routes(world)
        if before == [(p["x"],p["y"]) for p in world["objects"]]:
            break
    else:
        raise ValueError(f"{name}: resource approaches did not settle")
    apply_encounter_overrides(world, profile)
    apply_tile_overrides(world, profile)
    world["notes"] = f"Authored T1 {profile['theme']} district; four road mouths, quiet bank pads, and stable entity slots."
