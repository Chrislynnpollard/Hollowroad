#!/usr/bin/env python3
"""Export two palette-locked 32x48 variants for every woodcutting tree family."""
import json
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
PACK = ROOT / "assets" / "woodland"
source = Image.open(PACK / "source" / "tree_variants_source.png").convert("RGBA")
palette = [tuple(bytes.fromhex(c[1:])) for c in json.loads((PACK / "palette.json").read_text())["colors"]]
manifest = json.loads((PACK / "assets.json").read_text())
index = json.loads((PACK / "rgb565" / "index.json").read_text())
families = ("tree_dead", "fir_sparse", "birch_sapling", "fir_dense")
preview = Image.new("RGBA", (4 * 32, 2 * 48), palette[36] + (255,))

for column, family in enumerate(families):
    base_meta = manifest["assets"][family]
    for row, suffix in enumerate(("a", "b")):
        name = f"{family}_{suffix}"
        cell = source.crop((column * source.width // 4, row * source.height // 2,
                            (column + 1) * source.width // 4, (row + 1) * source.height // 2))
        bounds = cell.getchannel("A").point(lambda alpha: 255 if alpha >= 48 else 0).getbbox()
        if not bounds:
            raise ValueError(f"empty source cell for {name}")
        crop = cell.crop(bounds)
        crop.thumbnail((31, 47), Image.Resampling.NEAREST)
        canvas = Image.new("RGBA", (32, 48))
        canvas.alpha_composite(crop, ((32 - crop.width) // 2, 47 - crop.height))
        ids = []
        for red, green, blue, alpha in canvas.getdata():
            ids.append(0 if alpha < 72 else min(range(1, 64), key=lambda i:
                (red-palette[i][0])**2 + (green-palette[i][1])**2 + (blue-palette[i][2])**2))
        native = Image.new("RGBA", (32, 48))
        native.putdata([palette[i] + (255 if i else 0,) for i in ids])
        native.save(PACK / "sprites" / f"{name}.png")
        (PACK / "rgb565" / f"{name}.idx8").write_bytes(bytes(ids))
        manifest["assets"][name] = {
            **base_meta, "file": f"sprites/{name}.png", "variant_of": family
        }
        index["assets"][name] = {"file": f"{name}.idx8", "width": 32, "height": 48, "bytes": len(ids)}
        preview.alpha_composite(native, (column * 32, row * 48))

(PACK / "assets.json").write_text(json.dumps(manifest, indent=2) + "\n")
(PACK / "rgb565" / "index.json").write_text(json.dumps(index, indent=2) + "\n")
preview.save(PACK / "previews" / "tree_variants_native.png")
preview.resize((512, 384), Image.Resampling.NEAREST).save(PACK / "previews" / "tree_variants_4x.png")
print("Exported eight tree variants.")
