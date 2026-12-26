#!/usr/bin/env python3
"""Export seamless cave floors and transparent floor-to-darkness wall edges."""

import json
from pathlib import Path

from PIL import Image


ROOT = Path(__file__).resolve().parents[1]
PACK = ROOT / "assets" / "woodland"
SOURCE = PACK / "source" / "cave_terrain_source.png"
FLOORS = ("plain", "pebbles", "cracks", "damp")
EDGES = ("north", "east", "south", "west")


def nearest_palette(pixel, palette, transparent=True):
    r, g, b, a = pixel
    if transparent and a < 72:
        return 0
    return min(range(1, len(palette)), key=lambda i: (
        (r - palette[i][0]) ** 2 + (g - palette[i][1]) ** 2 + (b - palette[i][2]) ** 2
    ))


def write_asset(name, image, palette, manifest, index, kind="tile"):
    ids = [nearest_palette(pixel, palette, transparent=kind != "tile") for pixel in image.getdata()]
    if kind == "tile":
        ids = [value or 31 for value in ids]
    native = Image.new("RGBA", image.size)
    native.putdata([palette[value] + (255 if value else 0,) for value in ids])
    native.save(PACK / "sprites" / f"{name}.png")
    (PACK / "rgb565" / f"{name}.idx8").write_bytes(bytes(ids))
    manifest["assets"][name] = {
        "file": f"sprites/{name}.png", "size": list(image.size), "pivot": [0, 0],
        "kind": kind, "region": "cave"
    }
    index["assets"][name] = {
        "file": f"{name}.idx8", "width": image.width, "height": image.height,
        "bytes": image.width * image.height
    }
    return native


def main():
    source = Image.open(SOURCE).convert("RGBA")
    palette = [tuple(bytes.fromhex(c[1:])) for c in json.loads((PACK / "palette.json").read_text())["colors"]]
    manifest = json.loads((PACK / "assets.json").read_text())
    index = json.loads((PACK / "rgb565" / "index.json").read_text())
    for obsolete in ("cave_wall", "cave_floor", "cave_floor_cracked"):
        manifest["assets"].pop(obsolete, None)
        index["assets"].pop(obsolete, None)
    cell_w, cell_h = source.width // 4, source.height // 2

    floors = []
    for column, suffix in enumerate(FLOORS):
        cell = source.crop((column * cell_w, 0, (column + 1) * cell_w, cell_h))
        # The source presentation has a thin dark gutter around each concept cell.
        # Remove it before reduction; retaining it would recreate the tile grid.
        margin_x, margin_y = cell_w // 24, cell_h // 24
        cell = cell.crop((margin_x, margin_y, cell_w - margin_x, cell_h - margin_y))
        floor = cell.resize((16, 16), Image.Resampling.NEAREST)
        floors.append(floor)

    # All variants share a wrapping perimeter taken from the plain tile. Adjacent
    # variants therefore meet cleanly while their sparse interior details differ.
    seam_pixels = floors[0].load()
    horizontal = [seam_pixels[x, 8] for x in range(16)]
    vertical = [seam_pixels[8, y] for y in range(16)]
    corner = seam_pixels[8, 8]
    horizontal[0] = horizontal[15] = corner
    vertical[0] = vertical[15] = corner
    for floor in floors:
        pixels = floor.load()
        for x in range(16):
            pixels[x, 0] = horizontal[x]
            pixels[x, 15] = horizontal[x]
        for y in range(16):
            pixels[0, y] = vertical[y]
            pixels[15, y] = vertical[y]

    native_floors = [write_asset(f"cave_floor_{suffix}", floor, palette, manifest, index)
                     for suffix, floor in zip(FLOORS, floors)]
    native_edges = []
    for column, direction in enumerate(EDGES):
        cell = source.crop((column * cell_w, cell_h, (column + 1) * cell_w, source.height))
        edge = cell.resize((16, 16), Image.Resampling.NEAREST)
        native_edges.append(write_asset(f"cave_edge_{direction}", edge, palette, manifest, index, "overlay"))

    (PACK / "assets.json").write_text(json.dumps(manifest, indent=2) + "\n")
    (PACK / "rgb565" / "index.json").write_text(json.dumps(index, indent=2) + "\n")

    preview = Image.new("RGBA", (64, 32), (0, 0, 0, 255))
    for column, image in enumerate(native_floors):
        preview.alpha_composite(image, (column * 16, 0))
        preview.alpha_composite(image, (column * 16, 16))
        preview.alpha_composite(native_edges[column], (column * 16, 16))
    preview.resize((512, 256), Image.Resampling.NEAREST).save(PACK / "previews" / "cave_terrain_8x.png")
    print("Exported four seamless cave floors and four directional wall-edge overlays.")


if __name__ == "__main__":
    main()
