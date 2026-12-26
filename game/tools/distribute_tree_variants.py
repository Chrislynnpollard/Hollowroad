#!/usr/bin/env python3
"""Deterministically distribute tree variants without moving map objects."""
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MAPS = ROOT / "assets" / "woodland" / "maps"
world_path = MAPS / "woodland_roads.json"
tmj_path = MAPS / "woodland_roads.tmj"
world = json.loads(world_path.read_text())
tmj = json.loads(tmj_path.read_text())
props = next(layer for layer in tmj["layers"] if layer["name"] == "Props")["objects"]
families = {"tree_dead", "fir_sparse", "birch_sapling", "fir_dense"}
counts = {}

if len(props) != len(world["objects"]):
    raise ValueError("JSON and Tiled prop counts differ")
for index, (item, tiled) in enumerate(zip(world["objects"], props)):
    family = item["asset"].removesuffix("_a").removesuffix("_b")
    if family not in families:
        continue
    # Coordinate hashing gives a stable, irregular 1/3 split without runtime randomness.
    variant = (item["x"] * 17 + item["y"] * 31 + index * 13) % 3
    name = family if variant == 0 else f"{family}_{'a' if variant == 1 else 'b'}"
    item["asset"] = name
    tiled["name"] = name
    for prop in tiled.get("properties", []):
        if prop["name"] == "asset":
            prop["value"] = name
    counts[name] = counts.get(name, 0) + 1

world_path.write_text(json.dumps(world, indent=2) + "\n")
tmj_path.write_text(json.dumps(tmj, indent=2) + "\n")
print("Distributed tree models:", ", ".join(f"{name}={count}" for name, count in sorted(counts.items())))
