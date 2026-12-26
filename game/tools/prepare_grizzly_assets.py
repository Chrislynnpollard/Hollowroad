#!/usr/bin/env python3
"""Slice both grizzly source sheets into native palette-locked frames."""

import json
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
PACK = ROOT / "assets" / "woodland"
DIRECTIONS = ("south", "west", "east", "north")
STATES = ("idle", "walk", "swipe")
SIZE = (48, 48)

manifest = json.loads((PACK / "assets.json").read_text())
index = json.loads((PACK / "rgb565" / "index.json").read_text())
palette = [tuple(bytes.fromhex(c[1:])) for c in json.loads((PACK / "palette.json").read_text())["colors"]]


def export_sheet(source_name, prefix, preview_name):
    source = Image.open(PACK / "source" / source_name).convert("RGBA")
    cell_w, cell_h = source.width // 4, source.height // 3
    preview = Image.new("RGBA", (4 * 48, 3 * 48), palette[36] + (255,))
    for row, state in enumerate(STATES):
        for column, direction in enumerate(DIRECTIONS):
            name = f"{prefix}_{direction}_{state}"
            cell = source.crop((column * cell_w, row * cell_h,
                                source.width if column == 3 else (column + 1) * cell_w,
                                source.height if row == 2 else (row + 1) * cell_h))
            bounds = cell.getchannel("A").point(lambda a: 255 if a >= 48 else 0).getbbox()
            if not bounds:
                raise ValueError(f"empty source cell for {name}")
            crop = cell.crop(bounds)
            crop.thumbnail((46, 46), Image.Resampling.NEAREST)
            canvas = Image.new("RGBA", SIZE)
            canvas.alpha_composite(crop, ((48 - crop.width) // 2, 47 - crop.height))
            ids = []
            for r, g, b, a in canvas.getdata():
                ids.append(0 if a < 72 else min(range(1, 64), key=lambda i:
                    sum((value - color) ** 2 for value, color in zip((r, g, b), palette[i]))))
            native = Image.new("RGBA", SIZE)
            native.putdata([palette[i] + (255 if i else 0,) for i in ids])
            native.save(PACK / "sprites" / f"{name}.png")
            payload = bytes(ids)
            (PACK / "rgb565" / f"{name}.idx8").write_bytes(payload)
            manifest["assets"][name] = {
                "file": f"sprites/{name}.png", "size": [48, 48], "pivot": [24, 46],
                "collision": {"shape": "ellipse", "center": [24, 38], "radii": [13, 8]},
                "kind": "enemy", "region": "cave" if prefix == "dark_grizzly" else "woodland",
                "sort_mode": "foot_y",
            }
            index["assets"][name] = {
                "file": f"{name}.idx8", "width": 48, "height": 48, "bytes": len(payload)
            }
            preview.alpha_composite(native, (column * 48, row * 48))
    preview.save(PACK / "previews" / f"{preview_name}_native.png")
    preview.resize((768, 576), Image.Resampling.NEAREST).save(PACK / "previews" / f"{preview_name}_4x.png")


export_sheet("grizzly_boss_source.png", "grizzly", "grizzly")
export_sheet("dark_grizzly_source.png", "dark_grizzly", "dark_grizzly")
(PACK / "assets.json").write_text(json.dumps(manifest, indent=2) + "\n")
(PACK / "rgb565" / "index.json").write_text(json.dumps(index, indent=2) + "\n")
print("Exported 24 native frames for the woodland and dark cave grizzlies.")
