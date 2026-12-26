#!/usr/bin/env python3
"""Validate all native tree-tier stump exports against the locked palette."""
import json
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
PACK = ROOT / "assets" / "woodland"
manifest = json.loads((PACK / "assets.json").read_text())["assets"]
index = json.loads((PACK / "rgb565" / "index.json").read_text())["assets"]
palette = [tuple(bytes.fromhex(c[1:])) for c in json.loads((PACK / "palette.json").read_text())["colors"]]
names = ("stump_normal", "stump_oak", "stump_maple", "stump_yew")

payloads = []
for name in names:
    meta, binary = manifest[name], index[name]
    image = Image.open(PACK / meta["file"]).convert("RGBA")
    values = (PACK / "rgb565" / binary["file"]).read_bytes()
    assert image.size == (24, 24) and meta["pivot"] == [12, 22] and len(values) == 576
    assert max(values) < 64 and any(values)
    for pixel, value in zip(image.getdata(), values):
        assert pixel == palette[value] + (255 if value else 0,)
    payloads.append(values)

assert len(set(payloads)) == len(names), "each tree tier needs a distinct stump"
print("PASS: four distinct native tree-tier stumps match the locked palette and binary exports.")
