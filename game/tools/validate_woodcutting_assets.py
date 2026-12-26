#!/usr/bin/env python3
"""Validate the native axe and firewood exports against the locked palette."""
import json
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
PACK = ROOT / "assets" / "woodland"
manifest = json.loads((PACK / "assets.json").read_text())["assets"]
index = json.loads((PACK / "rgb565" / "index.json").read_text())["assets"]
palette = [tuple(bytes.fromhex(c[1:])) for c in json.loads((PACK / "palette.json").read_text())["colors"]]

for name in ("wood_axe", "firewood_logs"):
    meta, binary = manifest[name], index[name]
    image = Image.open(PACK / meta["file"]).convert("RGBA")
    values = (PACK / "rgb565" / binary["file"]).read_bytes()
    assert image.size == (16, 16) and meta["pivot"] == [8, 14] and len(values) == 256
    assert max(values) < 64 and any(values)
    for pixel, value in zip(image.getdata(), values):
        assert pixel == palette[value] + (255 if value else 0,)

print("PASS: axe and firewood are native 16x16 locked-palette exports.")
