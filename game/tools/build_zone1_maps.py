#!/usr/bin/env python3
"""Build the eight authored maps in the tier-one ring.

Districts keep aligned road mouths and stable runtime object slots while
receiving authored routes, regional glades, resources, and bank stops from
tier1_districts.json. Center-facing encounters keep their gentler scaling;
corner chunks retain boss/rare rooms.
"""
import copy
import json
from build_frontier_maps import dress_existing
from pathlib import Path
from tidy_world_layout import tidy
from dress_tier1 import dress

ROOT = Path(__file__).resolve().parents[1]
PACK = ROOT / "assets" / "woodland"

ZONE1_MAPS = (
    ("mosswatch_hollow", -1, -1, True, 1),
    ("oldwood_approach", 0, -1, False, 2),
    ("waystone_grove", 1, -1, True, 3),
    ("rootbound_trail", -1, 0, False, 4),
    ("fernwater_crossing", 1, 0, False, 5),
    ("bramble_den", -1, 1, True, 6),
    ("sunward_path", 0, 1, False, 7),
    ("stonebloom_clearing", 1, 1, True, 8),
)


def inward_distance(x, y, chunk_x, chunk_y):
    """Distance from the nearest edge of this chunk that faces the home tile."""
    distances = []
    if chunk_x < 0:
        distances.append(768 - x)
    elif chunk_x > 0:
        distances.append(x)
    if chunk_y < 0:
        distances.append(768 - y)
    elif chunk_y > 0:
        distances.append(y)
    return min(distances)


def build_maps():
    original = json.loads((PACK / "maps/woodland_field.json").read_text())
    tidy(original)
    for name, chunk_x, chunk_y, corner, seed in ZONE1_MAPS:
        world = copy.deepcopy(original)
        world["zone_name"] = name
        world["chunk"] = [chunk_x, chunk_y]
        world["notes"] = (
            "Tier 1 ring map. Center-facing approaches retain familiar woodland; "
            "old roots, moss, and darker growth increase toward the outer edges."
        )
        for i, obj in enumerate(world["objects"]):
            depth = inward_distance(obj["x"], obj["y"], chunk_x, chunk_y)
            if obj["asset"] == "gloam_waystone":
                obj["asset"] = "rune_stone_moss"
                obj["landmark"] = name
            if depth > 256:
                if obj["asset"].startswith("gloam_pine_"):
                    obj["asset"] = "fir_dense"
                elif obj["asset"] == "gloam_blackwood":
                    obj["asset"] = "tree_dead"
                elif obj["asset"] == "gloam_mushrooms":
                    obj["asset"] = "mushroom_patch"
                if obj["asset"].startswith("fir_dense") and (i + seed) % 5 == 0:
                    obj["asset"] = "fir_sparse"
                if obj["asset"] == "thorn_bush" and (i + seed) % 2 == 0:
                    obj["asset"] = "twisted_roots"
                if depth > 480 and obj["asset"].startswith("fir_dense") and (i + seed) % 7 == 0:
                    obj["asset"] = ("gloam_pine_a", "gloam_pine_b", "gloam_pine_c")[(i + seed) % 3]
                if corner and depth > 420 and obj["asset"] == "mushroom_patch" and (i + seed) % 3 == 0:
                    obj["asset"] = "gloam_mushrooms"

            if corner and obj["id"] in ("prop_177", "prop_178"):
                obj["x"] += -64 if obj["id"] == "prop_177" else 64
            if corner and obj["id"] == "prop_296":
                obj["y"] = 138

        if corner:
            stones = [o for o in world["objects"] if o["asset"] == "boulder_moss" and o["y"] < 480][:4]
            for obj, (x, y) in zip(stones, ((536, 32), (632, 32), (536, 128), (616, 128))):
                obj["asset"] = "rune_stone_moss"
                obj["x"], obj["y"] = x, y
        for index, encounter in enumerate(world["encounter_markers"]):
            depth = inward_distance(encounter["x"], encounter["y"], chunk_x, chunk_y)
            encounter["level_bonus"] = 0 if depth <= 256 else 1 if depth <= 512 else 2
            if index == 7:
                encounter["enemy"] = "great_grizzly" if corner else "wood_rat"
                encounter["level_bonus"] = 3 if corner else max(2, encounter["level_bonus"])
            elif encounter["enemy"] == "great_grizzly":
                encounter["enemy"] = "wood_rat"

        if name == "oldwood_approach":
            camp = json.loads((PACK / "maps/logging_camp.json").read_text())
            marker = world["encounter_markers"][camp["encounter"]]
            marker.update(x=camp["warden"][0], y=camp["warden"][1], activation_radius=30,
                          leash_radius=44, level_bonus=1)
            x,y = camp["cache"]
            world["_discovery_pads"] = [(x-16,y-20,x+16,y+24)]
        dress(world, name, corner)
        world.pop("_discovery_pads", None)
        dress_existing(world,name)
        (PACK / "maps" / f"{name}.json").write_text(json.dumps(world, indent=2) + "\n")


if __name__ == "__main__":
    build_maps()
