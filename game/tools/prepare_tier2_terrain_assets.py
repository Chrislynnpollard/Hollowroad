#!/usr/bin/env python3
"""Build the palette-locked tier-2 upland terrain and road tiles."""

from __future__ import annotations

import json
import random
from pathlib import Path

from PIL import Image, ImageDraw


ROOT = Path(__file__).resolve().parents[1]
PACK = ROOT / "assets" / "woodland"
SOURCE = PACK / "source" / "tier2_upland_terrain_source.png"
PREFIX = "tier2_tile_"
TILE_SIZE = 16


def nearest(palette: list[tuple[int, int, int]], color: tuple[int, int, int]) -> int:
    return min(range(1, len(palette)), key=lambda i: sum((a - b) ** 2 for a, b in zip(palette[i], color)))


def terrain_pixel(x: int, y: int, variant: int, colors: dict[str, int]) -> int:
    # Keep tile perimeters quiet so every variation can border every other one.
    if x in (0, 15) or y in (0, 15):
        return colors["grass"]
    roll = random.Random(2200 + variant * 257 + y * 17 + x).random()
    if roll < (0.045 + variant * 0.008):
        return colors["sage"]
    if roll < (0.075 + variant * 0.012):
        return colors["dry"]
    if roll < (0.095 + variant * 0.01):
        return colors["dark"]
    return colors["grass"]


def road_at(mask: int, x: int, y: int) -> bool:
    # N/E/S/W bits match the tier-1 road contract. All edge mouths occupy
    # pixels 4..11, so a road crosses chunk tiers without a visible offset.
    center = (x - 7.5) ** 2 + (y - 7.5) ** 2 <= 27
    return center or bool(mask & 1 and 4 <= x <= 11 and y <= 8) \
        or bool(mask & 2 and x >= 7 and 4 <= y <= 11) \
        or bool(mask & 4 and 4 <= x <= 11 and y >= 7) \
        or bool(mask & 8 and x <= 8 and 4 <= y <= 11)


def build_tile(number: int, colors: dict[str, int]) -> list[int]:
    variant = number & 3
    pixels = [terrain_pixel(x, y, variant, colors) for y in range(16) for x in range(16)]
    if 4 <= number < 20:
        mask = number - 4
        road = {(x, y) for y in range(16) for x in range(16) if road_at(mask, x, y)}
        fringe = {(x, y) for x, y in road for x, y in
                  ((x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1))
                  if 0 <= x < 16 and 0 <= y < 16 and (x, y) not in road}
        for x, y in fringe:
            pixels[y * 16 + x] = colors["road_edge"]
        for x, y in road:
            roll = random.Random(4200 + mask * 313 + y * 19 + x).random()
            pixels[y * 16 + x] = colors["road_light"] if roll < .08 else (
                colors["road_dark"] if roll < .19 else colors["road"])
    elif number == 20:  # dry grass scatter
        for x, y in ((3, 4), (4, 4), (10, 3), (11, 4), (7, 10), (8, 11), (12, 12)):
            pixels[y * 16 + x] = colors["dry"]
    elif number == 21:  # slate chips
        for x, y in ((4, 5), (5, 5), (10, 9), (11, 9), (8, 12)):
            pixels[y * 16 + x] = colors["stone"]
    elif number == 22:  # sage ground
        for y in range(2, 14):
            for x in range(2, 14):
                if (x * 5 + y * 3) % 11 < 4:
                    pixels[y * 16 + x] = colors["sage"]
    elif number == 23:  # continuous exposed earth for connected clearing tiles
        for y in range(16):
            for x in range(16):
                # Matching soil-colored edges join without a repeated inset
                # oval or grid. The map supplies a dry-grass fringe outside.
                scatter = (x * 11 + y * 17) % 37
                pixels[y * 16 + x] = colors["road_dark"] if 0 < x < 15 and 0 < y < 15 and scatter < 3 else colors["road_edge"]
    return pixels


def main() -> None:
    if not SOURCE.exists():
        raise FileNotFoundError(f"missing generated source art: {SOURCE}")
    # Opening the source makes it a required, validated input rather than an
    # unattached mood board. The final tiny tiles use hand-controlled clusters.
    source = Image.open(SOURCE)
    if source.width < 512 or source.height < 512:
        raise ValueError("tier-2 source art is unexpectedly small")

    palette = [tuple(bytes.fromhex(value[1:]))
               for value in json.loads((PACK / "palette.json").read_text())["colors"]]
    colors = {
        "grass": nearest(palette, (70, 80, 57)),
        "sage": nearest(palette, (98, 105, 74)),
        "dry": nearest(palette, (139, 101, 41)),
        "dark": nearest(palette, (49, 64, 41)),
        "road": nearest(palette, (106, 85, 57)),
        "road_edge": nearest(palette, (82, 64, 49)),
        "road_dark": nearest(palette, (74, 60, 49)),
        "road_light": nearest(palette, (131, 101, 65)),
        "stone": nearest(palette, (131, 133, 131)),
    }
    manifest = json.loads((PACK / "assets.json").read_text())
    index = json.loads((PACK / "rgb565" / "index.json").read_text())
    preview = Image.new("RGBA", (8 * 24, 3 * 24), (16, 24, 24, 255))
    atlas = Image.new("RGBA", (8 * 16, 3 * 16))
    labels = Image.new("RGBA", (8 * 64, 3 * 72), (12, 18, 18, 255))
    label_draw = ImageDraw.Draw(labels)

    for number in range(24):
        name = f"{PREFIX}{number:02}"
        ids = build_tile(number, colors)
        native = Image.new("RGBA", (16, 16))
        native.putdata([palette[value] + (255,) for value in ids])
        native.save(PACK / "sprites" / f"{name}.png")
        (PACK / "rgb565" / f"{name}.idx8").write_bytes(bytes(ids))
        meta = {
            "file": f"sprites/{name}.png", "size": [16, 16], "pivot": [0, 0],
            "collision": None, "kind": "tile", "region": "tier2",
            "road_mask": number - 4 if 4 <= number < 20 else None,
        }
        manifest["assets"][name] = meta
        index["assets"][name] = {"file": f"{name}.idx8", "width": 16, "height": 16, "bytes": 256}
        preview.alpha_composite(native, ((number % 8) * 24 + 4, (number // 8) * 24 + 4))
        atlas.alpha_composite(native, ((number % 8) * 16, (number // 8) * 16))
        enlarged = native.resize((64, 64), Image.Resampling.NEAREST)
        labels.alpha_composite(enlarged, ((number % 8) * 64, (number // 8) * 72))
        label_draw.text(((number % 8) * 64 + 2, (number // 8) * 72 + 62), f"{number:02}", fill=(240, 230, 190, 255))

    (PACK / "assets.json").write_text(json.dumps(manifest, indent=2) + "\n")
    (PACK / "rgb565" / "index.json").write_text(json.dumps(index, indent=2) + "\n")
    (PACK / "atlases").mkdir(exist_ok=True)
    atlas.save(PACK / "atlases" / "tier2_upland.png")
    (PACK / "tilesets").mkdir(exist_ok=True)
    tileset = {
        "type": "tileset", "version": "1.10", "tiledversion": "1.11.2",
        "name": "tier2_upland", "tilewidth": 16, "tileheight": 16,
        "tilecount": 24, "columns": 8, "image": "../atlases/tier2_upland.png",
        "imagewidth": 128, "imageheight": 48,
        "properties": [
            {"name": "biome_tier", "type": "int", "value": 2},
            {"name": "chunk_ring_rule", "type": "string", "value": "max(abs(x),abs(y)) == 2"},
            {"name": "road_contract", "type": "string", "value": "N=1,E=2,S=4,W=8; mouths pixels 4..11"},
        ],
        "tiles": [
            {"id": number, "properties": [
                {"name": "road_mask", "type": "int", "value": number - 4},
                {"name": "terrain", "type": "string", "value": "road"},
            ]} for number in range(4, 20)
        ],
    }
    (PACK / "tilesets" / "tier2_upland.tsj").write_text(json.dumps(tileset, indent=2) + "\n")
    preview.resize((768, 288), Image.Resampling.NEAREST).save(PACK / "previews" / "tier2_upland_tiles_4x.png")
    labels.save(PACK / "previews" / "tier2_upland_tiles_labeled_4x.png")
    print("Exported 24 tier-2 upland terrain tiles with 16 matching road masks.")


if __name__ == "__main__":
    main()
