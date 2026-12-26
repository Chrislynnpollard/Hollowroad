#!/usr/bin/env python3
"""Validate the native directional grizzly boss frames."""
import json
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
PACK = ROOT / "assets" / "woodland"
manifest = json.loads((PACK / "assets.json").read_text())["assets"]
index = json.loads((PACK / "rgb565" / "index.json").read_text())["assets"]
palette = [tuple(bytes.fromhex(c[1:])) for c in json.loads((PACK / "palette.json").read_text())["colors"]]
for prefix in ("grizzly", "dark_grizzly"):
    for direction in ("north", "east", "south", "west"):
        for state in ("idle", "walk", "swipe"):
            name = f"{prefix}_{direction}_{state}"
            meta, binary = manifest[name], index[name]
            image = Image.open(PACK / meta["file"]).convert("RGBA")
            values = (PACK / "rgb565" / binary["file"]).read_bytes()
            assert image.size == (48,48) and meta["pivot"] == [24,46] and len(values) == 48*48
            assert max(values) < 64 and any(values)
            for pixel, value in zip(image.getdata(), values):
                assert pixel == palette[value] + (255 if value else 0,)
print("PASS: 24 woodland and cave grizzly frames match the locked palette and binary exports.")
