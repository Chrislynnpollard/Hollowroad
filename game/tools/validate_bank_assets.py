#!/usr/bin/env python3
"""Validate native closed/open bank chest exports against the locked palette."""
import json
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
PACK = ROOT / "assets" / "woodland"
manifest = json.loads((PACK / "assets.json").read_text())["assets"]
index = json.loads((PACK / "rgb565" / "index.json").read_text())["assets"]
palette = [tuple(bytes.fromhex(c[1:])) for c in json.loads((PACK / "palette.json").read_text())["colors"]]
payloads = []
for name in ("bank_chest_closed", "bank_chest_open"):
    meta, binary = manifest[name], index[name]
    image = Image.open(PACK / meta["file"]).convert("RGBA")
    values = (PACK / "rgb565" / binary["file"]).read_bytes()
    assert image.size == (32, 32) and meta["pivot"] == [16, 30] and len(values) == 1024
    assert max(values) < 64 and any(values)
    for pixel, value in zip(image.getdata(), values):
        assert pixel == palette[value] + (255 if value else 0,)
    payloads.append(values)
assert payloads[0] != payloads[1]
print("PASS: closed/open 32x32 bank chests match the locked palette and indexed exports.")
