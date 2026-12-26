#!/usr/bin/env python3
"""Slice and palette-lock the Gloamwood district asset sheet."""
import json
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
PACK = ROOT / "assets" / "woodland"
source = Image.open(PACK / "source" / "gloamwood_source.png").convert("RGBA")
palette = [tuple(bytes.fromhex(c[1:])) for c in json.loads((PACK / "palette.json").read_text())["colors"]]
manifest = json.loads((PACK / "assets.json").read_text())
index = json.loads((PACK / "rgb565" / "index.json").read_text())
specs = (
    ("gloam_pine_a", 0, 0, (32, 48), (16, 46), {"shape":"rect", "rect":[12,40,8,6]}),
    ("gloam_pine_b", 1, 0, (32, 48), (16, 46), {"shape":"rect", "rect":[12,40,8,6]}),
    ("gloam_pine_c", 2, 0, (32, 48), (16, 46), {"shape":"rect", "rect":[12,40,8,6]}),
    ("gloam_blackwood", 0, 1, (32, 48), (16, 46), {"shape":"rect", "rect":[12,40,8,6]}),
    ("gloam_mushrooms", 1, 1, (24, 24), (12, 22), None),
    ("gloam_waystone", 2, 1, (32, 32), (16, 30), {"shape":"ellipse", "center":[16,27], "radii":[7,4]}),
)
preview = Image.new("RGBA", (3 * 48, 2 * 56), palette[36] + (255,))

for name, column, row, size, pivot, collision in specs:
    # The generated tree crowns extend below the visual row midpoint. The 600px
    # split preserves their roots without leaking them into the small-prop row.
    row_edges = (0, 600, source.height)
    cell = source.crop((column * source.width // 3, row_edges[row],
                        (column + 1) * source.width // 3, row_edges[row + 1]))
    bounds = cell.getchannel("A").point(lambda alpha: 255 if alpha >= 48 else 0).getbbox()
    if not bounds:
        raise ValueError(f"empty source cell for {name}")
    crop = cell.crop(bounds)
    crop.thumbnail((size[0] - 2, size[1] - 2), Image.Resampling.NEAREST)
    canvas = Image.new("RGBA", size)
    canvas.alpha_composite(crop, ((size[0] - crop.width)//2, size[1] - 1 - crop.height))
    ids = []
    for red, green, blue, alpha in canvas.getdata():
        ids.append(0 if alpha < 72 else min(range(1,64), key=lambda i:
            (red-palette[i][0])**2 + (green-palette[i][1])**2 + (blue-palette[i][2])**2))
    native = Image.new("RGBA", size)
    native.putdata([palette[i] + (255 if i else 0,) for i in ids])
    native.save(PACK / "sprites" / f"{name}.png")
    (PACK / "rgb565" / f"{name}.idx8").write_bytes(bytes(ids))
    manifest["assets"][name] = {"file":f"sprites/{name}.png", "size":list(size), "pivot":list(pivot),
        "collision":collision, "kind":"prop", "sort_mode":"foot_y", "region":"gloamwood"}
    index["assets"][name] = {"file":f"{name}.idx8", "width":size[0], "height":size[1], "bytes":len(ids)}
    preview.alpha_composite(native, (column*48+(48-size[0])//2, row*56+55-size[1]))

(PACK / "assets.json").write_text(json.dumps(manifest, indent=2)+"\n")
(PACK / "rgb565" / "index.json").write_text(json.dumps(index, indent=2)+"\n")
preview.save(PACK / "previews" / "gloamwood_native.png")
preview.resize((576,448), Image.Resampling.NEAREST).save(PACK / "previews" / "gloamwood_4x.png")
print("Exported six Gloamwood assets.")
