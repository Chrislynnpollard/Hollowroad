#!/usr/bin/env python3
"""Create and palette-lock the leather jacket icon and pose-matched overlays."""

import json
from pathlib import Path

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[1]
PACK = ROOT / "assets" / "woodland"
SPRITES = PACK / "sprites"
RGB565 = PACK / "rgb565"
SOURCE = PACK / "source"
PALETTE = [tuple(bytes.fromhex(color[1:])) for color in
           json.loads((PACK / "palette.json").read_text())["colors"]]
DIRECTIONS = ("north", "east", "south", "west")
STATES = ("idle", "action")

LEATHER = 62
LEATHER_SHADOW = 14
LEATHER_HIGHLIGHT = 63
LEATHER_EDGE = 45
BRASS = 52


def palette_image(image):
    ids = []
    for red, green, blue, alpha in image.getdata():
        if alpha < 72:
            ids.append(0)
        else:
            ids.append(min(range(1, 64), key=lambda index:
                           sum((value - target) ** 2
                               for value, target in zip((red, green, blue), PALETTE[index]))))
    native = Image.new("RGBA", image.size)
    native.putdata([PALETTE[index] + ((255,) if index else (0,)) for index in ids])
    return native, bytes(ids)


# Hand-authored native-pixel panels, fitted to the eight hero poses. Do not
# derive coverage from the torn cloth overlay (its mask includes neck/legs).
PANELS = {
    "south_idle": [(11,14),(13,13),(18,13),(20,14),(20,20),(11,20)],
    "south_action": [(14,14),(16,13),(20,13),(22,15),(22,20),(13,20)],
    "north_idle": [(11,14),(13,13),(18,13),(20,14),(20,20),(10,20)],
    "north_action": [(9,14),(11,13),(16,13),(19,14),(19,20),(8,20)],
    "east_idle": [(11,14),(14,13),(17,14),(18,16),(18,20),(11,20)],
    "east_action": [(8,14),(10,13),(14,13),(16,15),(16,20),(7,20)],
}
CAPS = {
    "south_idle": [[(8,14),(10,13),(12,14),(10,16),(8,16)],[(20,14),(22,13),(24,15),(22,16)]],
    "south_action": [[(9,13),(11,13),(12,15),(10,16),(9,15)],[(22,14),(24,13),(26,15),(24,16)]],
    "north_idle": [[(8,14),(10,13),(12,14),(10,16),(8,16)],[(19,14),(21,13),(23,15),(21,16)]],
    "north_action": [[(5,13),(7,13),(9,14),(7,16),(5,15)],[(18,13),(21,13),(23,14),(21,15)]],
    "east_idle": [[(9,14),(11,14),(13,15),(12,17),(10,16)]],
    "east_action": [[(5,13),(7,13),(9,14),(9,16),(6,16)]],
}

def leather_overlay(name):
    mirror=name.startswith("west_")
    template=name.replace("west_","east_")
    base=Image.open(SPRITES/f"hero_base_{name}.png").convert("RGBA")
    overlay=Image.new("RGBA",(32,32));draw=ImageDraw.Draw(overlay)
    def points(coords):return [(31-x if mirror else x,y) for x,y in coords]
    def polygon(coords,fill,outline=45):
        draw.polygon(points(coords),fill=PALETTE[fill]+(255,),outline=PALETTE[outline]+(255,))
    def line(coords,color):draw.line(points(coords),fill=PALETTE[color]+(255,))
    body=PANELS[template];polygon(body,43)
    left=min(x for x,y in body);right=max(x for x,y in body)
    center=(left+right)//2
    # Large quiet panels and deliberate seams read better than random speckling.
    polygon([(left+1,16),(center,16),(center,19),(left+1,19)],16,16)
    for cap in CAPS[template]:
        polygon(cap,16)
        line([(cap[0][0]+1,cap[0][1]),cap[1]],44)
    if template.startswith("north_"):
        line([(left+2,14),(right-2,14)],44) # shoulder yoke
        line([(center,15),(center,19)],22)
        line([(left+2,17),(left+2,18)],44) # stitched back panels
        line([(right-2,17),(right-2,18)],44)
    else:
        # Folded collar, dark opening, diagonal lapels, two small brass toggles.
        line([(center-2,13),(center-1,15),(center,16)],44)
        line([(center+2,13),(center+1,15),(center,16)],44)
        line([(center,16),(center,19)],45)
        line([(center+1,17),(center+1,17)],51)
        line([(center+1,19),(center+1,19)],51)
        line([(right-3,18),(right-1,18)],22) # one understated pocket flap
    line([(left+1,20),(right-1,20)],30)
    line([(center,20),(center+1,20)],51)
    # Keep the exact hero silhouette, hands, helmet, and legs untouched.
    alpha=base.getchannel("A")
    for y in range(32):
        for x in range(32):
            if not alpha.getpixel((x,y)):overlay.putpixel((x,y),(0,0,0,0))
    return overlay


def export(name, image, kind, extra):
    native, payload = palette_image(image)
    native.save(SPRITES / f"{name}.png")
    (RGB565 / f"{name}.idx8").write_bytes(payload)
    manifest["assets"][name] = {
        "file": f"sprites/{name}.png", "size": list(native.size),
        "pivot": [16, 30], "kind": kind, **extra,
    }
    index["assets"][name] = {
        "file": f"{name}.idx8", "width": native.width,
        "height": native.height, "bytes": len(payload),
    }
    return native


manifest = json.loads((PACK / "assets.json").read_text())
index = json.loads((RGB565 / "index.json").read_text())

# A compact jacket silhouette, with short sleeves and a split front, not a tunic.
icon=Image.new("RGBA",(32,32));icon_draw=ImageDraw.Draw(icon)
def icon_poly(coords,color,outline=45):
    icon_draw.polygon(coords,fill=PALETTE[color]+(255,),outline=PALETTE[outline]+(255,))
icon_poly([(10,7),(13,6),(18,6),(21,7),(26,13),(23,17),(21,15),(22,25),
           (17,26),(15,24),(13,26),(9,25),(10,15),(8,17),(5,13)],43)
icon_poly([(6,12),(10,8),(12,10),(9,15),(8,16)],16)
icon_poly([(20,9),(22,9),(25,13),(23,16),(21,14)],16)
icon_poly([(11,11),(15,14),(15,23),(10,24)],16,16)
icon_poly([(12,7),(14,8),(15,12),(11,10)],44)
icon_poly([(18,7),(20,10),(16,13),(16,9)],44)
icon_draw.line((15,13,15,24),fill=PALETTE[45]+(255,))
icon_draw.line((10,24,21,24),fill=PALETTE[30]+(255,))
for y in (15,19,23):icon_draw.point((16,y),fill=PALETTE[51]+(255,))
icon_draw.line((18,18,20,18),fill=PALETTE[22]+(255,))
icon_draw.point((10,9),fill=PALETTE[44]+(255,))
icon_path = SOURCE / "leather_jack_source.png"
palette_image(icon)[0].save(icon_path)
export("leather_jacket", icon, "item", {"slot": "chest", "tier": 4})

source_sheet = Image.new("RGBA", (256, 32))
preview = Image.new("RGBA", (288, 64), PALETTE[36] + (255,))
for direction_index, direction in enumerate(DIRECTIONS):
    for pose_index, state in enumerate(STATES):
        column = direction_index * 2 + pose_index
        overlay = leather_overlay(f"{direction}_{state}")
        source_sheet.alpha_composite(overlay, (column * 32, 0))
        name = f"equip_leather_jacket_{direction}_{state}"
        native = export(name, overlay, "equipment_overlay", {
            "slot": "chest", "direction": direction, "state": state,
        })
        base = Image.open(SPRITES / f"hero_base_{direction}_{state}.png").convert("RGBA")
        preview.alpha_composite(base, (32 + column * 32, 0))
        preview.alpha_composite(base, (32 + column * 32, 32))
        preview.alpha_composite(native, (32 + column * 32, 32))
preview.alpha_composite(icon, (0, 0))
preview.alpha_composite(icon, (0, 32))
source_sheet.save(SOURCE / "leather_jack_overlays_source.png")
preview.resize((1152, 256), Image.Resampling.NEAREST).save(
    PACK / "previews" / "leather_jacket_overlays_4x.png")

# The generated concept establishes the quiet brown panels, worn tan edges,
# reinforced knees and sparse brass rivets. Runtime overlays remain authored
# against the exact hero silhouettes so all eight poses stay pixel-perfect.
cap_icon = Image.new("RGBA", (32, 32))
cap_draw = ImageDraw.Draw(cap_icon)
icon_poly = lambda coords, color, outline=45: cap_draw.polygon(
    coords, fill=PALETTE[color] + (255,), outline=PALETTE[outline] + (255,))
icon_poly([(8,13),(10,9),(14,7),(19,8),(23,11),(24,16),(21,18),(10,18),(7,16)],43)
icon_poly([(10,14),(22,14),(21,17),(10,17)],16,16)
cap_draw.line((15,8,15,14), fill=PALETTE[44] + (255,))
cap_draw.point((9,14), fill=PALETTE[51] + (255,))
cap_draw.point((22,14), fill=PALETTE[51] + (255,))
export("leather_cap", cap_icon, "item", {"slot": "head", "tier": 2})

pants_icon = Image.new("RGBA", (32, 32))
pants_draw = ImageDraw.Draw(pants_icon)
pants_draw.polygon([(9,6),(23,6),(22,25),(17,25),(16,16),(15,25),(10,25)],
                   fill=PALETTE[43]+(255,), outline=PALETTE[45]+(255,))
pants_draw.rectangle((10,7,22,10), fill=PALETTE[16]+(255,))
pants_draw.line((16,11,16,20), fill=PALETTE[44]+(255,))
pants_draw.rectangle((10,17,14,20), fill=PALETTE[16]+(255,))
pants_draw.rectangle((18,17,22,20), fill=PALETTE[16]+(255,))
pants_draw.point((17,8), fill=PALETTE[51]+(255,))
export("leather_pants", pants_icon, "item", {"slot": "pants", "tier": 4})

set_preview = Image.new("RGBA", (8*32, 2*32), PALETTE[36]+(255,))
for direction_index, direction in enumerate(DIRECTIONS):
    for pose_index, state in enumerate(STATES):
        base = Image.open(SPRITES/f"hero_base_{direction}_{state}.png").convert("RGBA")
        bbox = base.getchannel("A").getbbox()
        top = bbox[1] if bbox else 4
        cap = Image.new("RGBA", (32,32))
        for y in range(top, min(top+7,32)):
            for x in range(32):
                if not base.getpixel((x,y))[3]:
                    continue
                edge = y == top or not base.getpixel((max(0,x-1),y))[3] or not base.getpixel((min(31,x+1),y))[3]
                color = 45 if edge else (44 if (x+y)%7==0 else 43)
                cap.putpixel((x,y), PALETTE[color]+(255,))
        cap_pen = ImageDraw.Draw(cap)
        cap_pen.line((8,top+6,23,top+6), fill=PALETTE[16]+(255,))
        cap_pen.point((9,top+5), fill=PALETTE[51]+(255,))
        cap_pen.point((22,top+5), fill=PALETTE[51]+(255,))

        pants = Image.open(SPRITES/f"equip_cloth_pants_3_{direction}_{state}.png").convert("RGBA")
        for y in range(32):
            for x in range(32):
                if not pants.getpixel((x,y))[3]:
                    continue
                color = 45 if pants.getpixel((x,y))[0] < 65 else (16 if y>=23 else 43)
                if y in (22,23) and (x+y)%3: color=44
                pants.putpixel((x,y), PALETTE[color]+(255,))
        save_x = (direction_index*2+pose_index)*32
        export(f"equip_leather_cap_{direction}_{state}", cap, "equipment_overlay",
               {"slot":"head", "direction":direction, "state":state})
        export(f"equip_leather_pants_{direction}_{state}", pants, "equipment_overlay",
               {"slot":"pants", "direction":direction, "state":state})
        set_preview.alpha_composite(base,(save_x,0)); set_preview.alpha_composite(cap,(save_x,0))
        set_preview.alpha_composite(base,(save_x,32)); set_preview.alpha_composite(pants,(save_x,32))
set_preview.resize((1024,256), Image.Resampling.NEAREST).save(
    PACK / "previews" / "leather_set_overlays_4x.png")

(PACK / "assets.json").write_text(json.dumps(manifest, indent=2) + "\n")
(RGB565 / "index.json").write_text(json.dumps(index, indent=2) + "\n")
print("Exported leather jacket, cap, pants, and 24 palette-locked overlays.")
