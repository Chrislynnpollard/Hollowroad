#!/usr/bin/env python3
"""Slice, palette-lock, and export the modular hero/equipment source sheets."""
import json
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
PACK = ROOT / "assets" / "woodland"
SPRITES = PACK / "sprites"
RGB565 = PACK / "rgb565"
PREVIEWS = PACK / "previews"

palette = [tuple(bytes.fromhex(c[1:])) for c in json.loads((PACK / "palette.json").read_text())["colors"]]
manifest = json.loads((PACK / "assets.json").read_text())
index = json.loads((RGB565 / "index.json").read_text())


def cell(image, columns, rows, column, row):
    return image.crop((column * image.width // columns, row * image.height // rows,
                       (column + 1) * image.width // columns, (row + 1) * image.height // rows))


def export(name, source, size, pivot, kind, extra=None):
    alpha = source.getchannel("A").point(lambda value: 255 if value >= 48 else 0)
    bounds = alpha.getbbox()
    if not bounds:
        raise ValueError(f"empty source cell for {name}")
    source = source.crop(bounds)
    source.thumbnail((size[0] - 2, size[1] - 2), Image.Resampling.NEAREST)
    canvas = Image.new("RGBA", size)
    canvas.alpha_composite(source, ((size[0] - source.width) // 2, size[1] - 1 - source.height))
    ids = []
    for red, green, blue, alpha_value in canvas.getdata():
        ids.append(0 if alpha_value < 72 else min(
            range(1, 64), key=lambda i: (red-palette[i][0])**2 + (green-palette[i][1])**2 + (blue-palette[i][2])**2))
    native = Image.new("RGBA", size)
    native.putdata([palette[i] + (255 if i else 0,) for i in ids])
    native.save(SPRITES / f"{name}.png")
    (RGB565 / f"{name}.idx8").write_bytes(bytes(ids))
    metadata = {"file": f"sprites/{name}.png", "size": list(size), "pivot": list(pivot), "kind": kind}
    if extra:
        metadata.update(extra)
    manifest["assets"][name] = metadata
    index["assets"][name] = {"file": f"{name}.idx8", "width": size[0], "height": size[1], "bytes": len(ids)}
    return native


hero_source = Image.open(PACK / "source" / "hero_unarmored_source.png").convert("RGBA")
directions = ("north", "east", "south", "west")
hero_preview = Image.new("RGBA", (4 * 32, 2 * 32), palette[36] + (255,))
for column, direction in enumerate(directions):
    for row, state in enumerate(("idle", "action")):
        name = f"hero_base_{direction}_{state}"
        native = export(name, cell(hero_source, 4, 2, column, row), (32, 32), (16, 30), "hero_base",
                        {"direction": direction, "state": state})
        hero_preview.alpha_composite(native, (column * 32, row * 32))

equipment_source = Image.open(PACK / "source" / "equipment_catalog_source.png").convert("RGBA")
rows = (
    ("sword", ("chipped", "short", "steel", "knight", "runed")),
    ("shield", ("wood", "iron", "steel", "tower", "runed")),
    ("bow", ("hunting", "reinforced", "yew", "war", "runed")),
    ("staff", ("oak", "runed", "elder", "teal", "archmage")),
)
equipment_preview = Image.new("RGBA", (5 * 16, 5 * 16), palette[36] + (255,))
for row, (category, tiers) in enumerate(rows):
    for column, tier in enumerate(tiers):
        name = f"equip_{category}_{tier}"
        native = export(name, cell(equipment_source, 5, 5, column, row), (16, 16), (8, 14), "equipment",
                        {"category": category, "tier": column + 1})
        equipment_preview.alpha_composite(native, (column * 16, row * 16))
native = export("equip_axe_wood", cell(equipment_source, 5, 5, 0, 4), (16, 16), (8, 14), "equipment",
                {"category": "axe", "tier": 1})
equipment_preview.alpha_composite(native, (0, 4 * 16))

rare_source = Image.open(PACK / "source" / "rare_boss_weapons_source.png").convert("RGBA")
# The generated concept sheet uses a near-black matte despite requesting alpha.
# Remove only that matte before cell cropping; dark weapon outlines remain opaque.
rare_pixels = []
for red, green, blue, alpha_value in rare_source.getdata():
    rare_pixels.append((red, green, blue, 0 if max(red, green, blue) <= 8 else alpha_value))
rare_source.putdata(rare_pixels)
rare_weapons = (
    ("mosswatch_fangblade", "sword"),
    ("waystone_longbow", "bow"),
    ("bramblethorn_staff", "staff"),
    ("stonebloom_axe", "axe"),
)
rare_preview = Image.new("RGBA", (4 * 16, 16), palette[36] + (255,))
for column, (weapon, category) in enumerate(rare_weapons):
    name = f"equip_rare_{weapon}"
    native = export(name, cell(rare_source, 4, 1, column, 0), (16, 16), (8, 14), "equipment",
                    {"category": category, "tier": 7, "rarity": "boss"})
    rare_preview.alpha_composite(native, (column * 16, 0))

(PACK / "assets.json").write_text(json.dumps(manifest, indent=2) + "\n")
(RGB565 / "index.json").write_text(json.dumps(index, indent=2) + "\n")
hero_preview.save(PREVIEWS / "hero_base_native.png")
hero_preview.resize((512, 256), Image.Resampling.NEAREST).save(PREVIEWS / "hero_base_4x.png")
equipment_preview.save(PREVIEWS / "equipment_catalog_native.png")
equipment_preview.resize((640, 640), Image.Resampling.NEAREST).save(PREVIEWS / "equipment_catalog_8x.png")
rare_preview.save(PREVIEWS / "rare_boss_weapons_native.png")
rare_preview.resize((512, 128), Image.Resampling.NEAREST).save(PREVIEWS / "rare_boss_weapons_8x.png")
print("Exported 8 hero base sprites, 21 shop equipment sprites, and 4 rare boss weapons.")
