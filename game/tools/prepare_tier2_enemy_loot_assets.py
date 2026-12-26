#!/usr/bin/env python3
"""Export palette-locked tier-2 enemy loot and White-Tusk's rare weapon."""

import json
from pathlib import Path

from PIL import Image


ROOT = Path(__file__).resolve().parents[1]
PACK = ROOT / "assets" / "woodland"
SOURCE = PACK / "source" / "tier2_enemy_loot_source.png"
ITEMS = (
    ("boar_hide", "material", {"source_enemy": "bristle_boar"}),
    ("boar_tusk", "material", {"source_enemy": "bristle_boar"}),
    ("slateback_pelt", "material", {"source_enemy": "slateback_wolf"}),
    ("wolf_fangs", "material", {"source_enemy": "slateback_wolf"}),
    ("carrion_feathers", "material", {"source_enemy": "carrion_hawk"}),
    ("equip_rare_ivory_goreblade", "equipment", {"source_enemy": "white_tusk", "category": "sword", "tier": 8, "rarity": "boss"}),
)
SIZE = (24, 24)


def remove_generated_matte(cell):
    """Flood away the smooth dark presentation matte without erasing items."""
    pixels = cell.load()
    background = set()
    pending = [(x, y) for x in range(cell.width) for y in (0, cell.height - 1)]
    pending += [(x, y) for y in range(cell.height) for x in (0, cell.width - 1)]
    background.update(pending)
    while pending:
        x, y = pending.pop()
        color = pixels[x, y][:3]
        for point in ((x-1, y), (x+1, y), (x, y-1), (x, y+1)):
            if point in background or not (0 <= point[0] < cell.width and 0 <= point[1] < cell.height):
                continue
            other = pixels[point[0], point[1]][:3]
            difference = sum((a-b) ** 2 for a, b in zip(color, other))
            if max(other) < 82 and difference < 260:
                background.add(point); pending.append(point)
    for x, y in background:
        red, green, blue, _ = pixels[x, y]
        pixels[x, y] = (red, green, blue, 0)
    return cell


def retain_largest_components(ids, width, height, count):
    visible = {(x, y) for y in range(height) for x in range(width) if ids[y * width + x]}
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
    keep = set().union(*sorted(components, key=len, reverse=True)[:count]) if components else set()
    for y in range(height):
        for x in range(width):
            if (x, y) not in keep:
                ids[y * width + x] = 0


def main():
    source = Image.open(SOURCE).convert("RGBA")
    manifest = json.loads((PACK / "assets.json").read_text())
    index = json.loads((PACK / "rgb565" / "index.json").read_text())
    palette = [tuple(bytes.fromhex(color[1:]))
               for color in json.loads((PACK / "palette.json").read_text())["colors"]]
    preview = Image.new("RGBA", (3 * 24, 2 * 24), palette[36] + (255,))
    cell_w, cell_h = source.width // 3, source.height // 2

    for number, (name, kind, extra) in enumerate(ITEMS):
        column, row = number % 3, number // 3
        cell = source.crop((column * cell_w, row * cell_h,
                            source.width if column == 2 else (column + 1) * cell_w,
                            source.height if row == 1 else (row + 1) * cell_h))
        cell = remove_generated_matte(cell)
        bounds = cell.getchannel("A").point(lambda alpha: 255 if alpha >= 48 else 0).getbbox()
        if not bounds:
            raise ValueError(f"empty source cell for {name}")
        crop = cell.crop(bounds)
        crop.thumbnail((22, 22), Image.Resampling.NEAREST)
        canvas = Image.new("RGBA", SIZE)
        canvas.alpha_composite(crop, ((24 - crop.width) // 2, 23 - crop.height))
        ids = []
        for red, green, blue, alpha in canvas.getdata():
            ids.append(0 if alpha < 72 else min(range(1, len(palette)), key=lambda i:
                (red-palette[i][0])**2 + (green-palette[i][1])**2 + (blue-palette[i][2])**2))
        if name in ("boar_tusk", "equip_rare_ivory_goreblade"):
            for y in range(3):
                ids[y * SIZE[0]:(y + 1) * SIZE[0]] = [0] * SIZE[0]
        retain_largest_components(ids, *SIZE, 2 if name == "wolf_fangs" else 1)
        native = Image.new("RGBA", SIZE)
        native.putdata([palette[value] + (255 if value else 0,) for value in ids])
        native.save(PACK / "sprites" / f"{name}.png")
        (PACK / "rgb565" / f"{name}.idx8").write_bytes(bytes(ids))
        metadata = {"file": f"sprites/{name}.png", "size": [24, 24], "pivot": [12, 22],
                    "kind": kind, "region": "tier2"}
        metadata.update(extra)
        manifest["assets"][name] = metadata
        index["assets"][name] = {"file": f"{name}.idx8", "width": 24, "height": 24, "bytes": 576}
        preview.alpha_composite(native, (column * 24, row * 24))

    (PACK / "assets.json").write_text(json.dumps(manifest, indent=2) + "\n")
    (PACK / "rgb565" / "index.json").write_text(json.dumps(index, indent=2) + "\n")
    preview.save(PACK / "previews" / "tier2_enemy_loot_native.png")
    preview.resize((576, 384), Image.Resampling.NEAREST).save(PACK / "previews" / "tier2_enemy_loot_8x.png")
    print("Exported five tier-2 materials and the Ivory Goreblade.")


if __name__ == "__main__":
    main()
