#!/usr/bin/env python3
"""Export closed/open woodland bank chests at native size and locked palette."""
import json
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
PACK = ROOT / "assets" / "woodland"
source = Image.open(PACK / "source" / "bank_chest_source.png").convert("RGBA")
manifest = json.loads((PACK / "assets.json").read_text())
index = json.loads((PACK / "rgb565" / "index.json").read_text())
palette = [tuple(bytes.fromhex(c[1:])) for c in json.loads((PACK / "palette.json").read_text())["colors"]]
names = ("bank_chest_closed", "bank_chest_open")
preview = Image.new("RGBA", (64, 32), palette[36] + (255,))

for column, name in enumerate(names):
    cell = source.crop((column * source.width // 2, 0, (column + 1) * source.width // 2, source.height))
    bounds = cell.getchannel("A").point(lambda a: 255 if a >= 48 else 0).getbbox()
    crop = cell.crop(bounds)
    crop.thumbnail((31, 31), Image.Resampling.NEAREST)
    canvas = Image.new("RGBA", (32, 32))
    canvas.alpha_composite(crop, ((32 - crop.width) // 2, 31 - crop.height))
    ids = []
    for r, g, b, a in canvas.getdata():
        ids.append(0 if a < 72 else min(range(1, 64), key=lambda i: sum((v-c)**2 for v,c in zip((r,g,b), palette[i]))))
    native = Image.new("RGBA", (32, 32))
    native.putdata([palette[i] + (255 if i else 0,) for i in ids])
    native.save(PACK / "sprites" / f"{name}.png")
    payload = bytes(ids)
    (PACK / "rgb565" / f"{name}.idx8").write_bytes(payload)
    manifest["assets"][name] = {
        "file": f"sprites/{name}.png", "size": [32, 32], "pivot": [16, 30],
        "kind": "prop", "sort_mode": "foot_y"
    }
    index["assets"][name] = {"file": f"{name}.idx8", "width": 32, "height": 32, "bytes": len(payload)}
    preview.alpha_composite(native, (column * 32, 0))

(PACK / "assets.json").write_text(json.dumps(manifest, indent=2) + "\n")
(PACK / "rgb565" / "index.json").write_text(json.dumps(index, indent=2) + "\n")
preview.save(PACK / "previews" / "bank_chests_native.png")
preview.resize((512, 256), Image.Resampling.NEAREST).save(PACK / "previews" / "bank_chests_8x.png")
print("Exported closed and open bank chest assets.")
