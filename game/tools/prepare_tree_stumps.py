#!/usr/bin/env python3
"""Export four tree-tier stumps at native size with the locked palette."""
import json
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
PACK = ROOT / "assets" / "woodland"
manifest = json.loads((PACK / "assets.json").read_text())
index = json.loads((PACK / "rgb565" / "index.json").read_text())
palette = [tuple(bytes.fromhex(c[1:])) for c in json.loads((PACK / "palette.json").read_text())["colors"]]
names = ("stump_normal", "stump_oak", "stump_maple", "stump_yew")
preview = Image.new("RGBA", (24 * len(names), 24), palette[36] + (255,))

for column, name in enumerate(names):
    source = Image.open(PACK / "source" / f"{name}_source.png").convert("RGBA")
    bounds = source.getchannel("A").point(lambda a: 255 if a >= 48 else 0).getbbox()
    crop = source.crop(bounds)
    crop.thumbnail((23, 23), Image.Resampling.NEAREST)
    canvas = Image.new("RGBA", (24, 24))
    canvas.alpha_composite(crop, ((24 - crop.width) // 2, 23 - crop.height))
    ids = []
    for r, g, b, a in canvas.getdata():
        ids.append(0 if a < 72 else min(range(1, 64), key=lambda i: sum((v-c)**2 for v,c in zip((r,g,b), palette[i]))))
    native = Image.new("RGBA", (24, 24))
    native.putdata([palette[i] + (255 if i else 0,) for i in ids])
    native.save(PACK / "sprites" / f"{name}.png")
    payload = bytes(ids)
    (PACK / "rgb565" / f"{name}.idx8").write_bytes(payload)
    manifest["assets"][name] = {
        "file": f"sprites/{name}.png", "size": [24, 24], "pivot": [12, 22],
        "kind": "prop", "sort_mode": "foot_y"
    }
    index["assets"][name] = {"file": f"{name}.idx8", "width": 24, "height": 24, "bytes": len(payload)}
    preview.alpha_composite(native, (column * 24, 0))

(PACK / "assets.json").write_text(json.dumps(manifest, indent=2) + "\n")
(PACK / "rgb565" / "index.json").write_text(json.dumps(index, indent=2) + "\n")
preview.save(PACK / "previews" / "tree_stumps_native.png")
preview.resize((96 * len(names), 96), Image.Resampling.NEAREST).save(PACK / "previews" / "tree_stumps_4x.png")
print("Exported normal, oak, maple, and yew stump assets.")
