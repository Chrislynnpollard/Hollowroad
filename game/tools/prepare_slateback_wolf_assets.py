#!/usr/bin/env python3
"""Slice the tier-2 slateback wolf source into palette-locked enemy frames."""

import json
from pathlib import Path

from PIL import Image


ROOT = Path(__file__).resolve().parents[1]
PACK = ROOT / "assets" / "woodland"
SOURCE = PACK / "source" / "slateback_wolf_source.png"
DIRECTIONS = ("south", "west", "east", "north")
STATES = ("idle", "walk", "bite")
SIZE = (40, 40)


def retain_main_silhouette(image):
    alpha = image.getchannel("A")
    visible = {(x, y) for y in range(image.height) for x in range(image.width)
               if alpha.getpixel((x, y)) >= 48}
    components = []
    while visible:
        pending = [visible.pop()]
        component = set(pending)
        while pending:
            x, y = pending.pop()
            for point in ((x-1, y), (x+1, y), (x, y-1), (x, y+1)):
                if point in visible:
                    visible.remove(point); component.add(point); pending.append(point)
        components.append(component)
    if not components:
        return image
    keep = max(components, key=len)
    pixels = image.load()
    for y in range(image.height):
        for x in range(image.width):
            if (x, y) not in keep:
                red, green, blue, _ = pixels[x, y]
                pixels[x, y] = (red, green, blue, 0)
    return image


def main():
    source = Image.open(SOURCE).convert("RGBA")
    manifest = json.loads((PACK / "assets.json").read_text())
    index = json.loads((PACK / "rgb565" / "index.json").read_text())
    palette = [tuple(bytes.fromhex(color[1:]))
               for color in json.loads((PACK / "palette.json").read_text())["colors"]]
    cell_w, cell_h = source.width // 4, source.height // 3
    preview = Image.new("RGBA", (4 * SIZE[0], 3 * SIZE[1]), palette[36] + (255,))

    for row, state in enumerate(STATES):
        for column, direction in enumerate(DIRECTIONS):
            name = f"slateback_wolf_{direction}_{state}"
            cell = source.crop((column * cell_w, row * cell_h,
                                source.width if column == 3 else (column + 1) * cell_w,
                                source.height if row == 2 else (row + 1) * cell_h))
            cell = retain_main_silhouette(cell)
            bounds = cell.getchannel("A").point(lambda alpha: 255 if alpha >= 48 else 0).getbbox()
            if not bounds:
                raise ValueError(f"empty source cell for {name}")
            crop = cell.crop(bounds)
            crop.thumbnail((38, 37), Image.Resampling.NEAREST)
            canvas = Image.new("RGBA", SIZE)
            canvas.alpha_composite(crop, ((SIZE[0] - crop.width) // 2, 39 - crop.height))
            ids = []
            for red, green, blue, alpha in canvas.getdata():
                ids.append(0 if alpha < 72 else min(range(1, len(palette)), key=lambda i:
                    (red-palette[i][0])**2 + (green-palette[i][1])**2 + (blue-palette[i][2])**2))
            native = Image.new("RGBA", SIZE)
            native.putdata([palette[value] + (255 if value else 0,) for value in ids])
            native.save(PACK / "sprites" / f"{name}.png")
            (PACK / "rgb565" / f"{name}.idx8").write_bytes(bytes(ids))
            manifest["assets"][name] = {
                "file": f"sprites/{name}.png", "size": list(SIZE), "pivot": [20, 38],
                "collision": {"shape": "ellipse", "center": [20, 33], "radii": [10, 5]},
                "kind": "enemy", "enemy": "slateback_wolf", "region": "tier2",
                "direction": direction, "state": state, "sort_mode": "foot_y",
            }
            index["assets"][name] = {
                "file": f"{name}.idx8", "width": SIZE[0], "height": SIZE[1],
                "bytes": SIZE[0] * SIZE[1],
            }
            preview.alpha_composite(native, (column * SIZE[0], row * SIZE[1]))

    (PACK / "assets.json").write_text(json.dumps(manifest, indent=2) + "\n")
    (PACK / "rgb565" / "index.json").write_text(json.dumps(index, indent=2) + "\n")
    preview.save(PACK / "previews" / "slateback_wolf_native.png")
    preview.resize((640, 480), Image.Resampling.NEAREST).save(PACK / "previews" / "slateback_wolf_4x.png")
    print("Exported 12 slateback wolf frames for tier 2.")


if __name__ == "__main__":
    main()
