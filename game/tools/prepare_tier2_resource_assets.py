#!/usr/bin/env python3
"""Export tier-2 gathering nodes and their depleted states."""

import json
from pathlib import Path

from PIL import Image


ROOT = Path(__file__).resolve().parents[1]
PACK = ROOT / "assets" / "woodland"
SOURCE = PACK / "source" / "tier2_resource_nodes_source.png"
NODES = (
    ("windpine", "windpine_stump", (40, 56), (28, 24), "tree", "windpine_logs"),
    ("slate_oak", "slate_oak_stump", (48, 56), (30, 24), "tree", "slate_oak_logs"),
    ("upland_herbs", "upland_herbs_picked", (32, 24), (32, 24), "forage", "upland_herbs"),
    ("tier2_runestone", "tier2_runestone_chipped", (40, 40), (40, 32), "magic_node", "runestones"),
)


def main():
    source = Image.open(SOURCE).convert("RGBA")
    manifest = json.loads((PACK / "assets.json").read_text())
    index = json.loads((PACK / "rgb565" / "index.json").read_text())
    palette = [tuple(bytes.fromhex(color[1:]))
               for color in json.loads((PACK / "palette.json").read_text())["colors"]]
    cell_w = source.width // 4
    row_split = source.height * 67 // 100
    preview = Image.new("RGBA", (4 * 56, 2 * 64), palette[36] + (255,))

    for column, (active, depleted, active_size, depleted_size, kind, resource) in enumerate(NODES):
        for row, (name, size, state) in enumerate(((active, active_size, "active"),
                                                   (depleted, depleted_size, "depleted"))):
            top, bottom = (0, row_split) if row == 0 else (row_split, source.height)
            cell = source.crop((column * cell_w, top,
                                source.width if column == 3 else (column + 1) * cell_w,
                                bottom))
            bounds = cell.getchannel("A").point(lambda alpha: 255 if alpha >= 48 else 0).getbbox()
            if not bounds:
                raise ValueError(f"empty source cell for {name}")
            crop = cell.crop(bounds)
            crop.thumbnail((size[0] - 2, size[1] - 2), Image.Resampling.NEAREST)
            canvas = Image.new("RGBA", size)
            canvas.alpha_composite(crop, ((size[0] - crop.width) // 2, size[1] - 1 - crop.height))
            ids = []
            for red, green, blue, alpha in canvas.getdata():
                ids.append(0 if alpha < 72 else min(range(1, len(palette)), key=lambda i:
                    (red-palette[i][0])**2 + (green-palette[i][1])**2 + (blue-palette[i][2])**2))
            native = Image.new("RGBA", size)
            native.putdata([palette[value] + (255 if value else 0,) for value in ids])
            native.save(PACK / "sprites" / f"{name}.png")
            (PACK / "rgb565" / f"{name}.idx8").write_bytes(bytes(ids))
            pivot = [size[0] // 2, size[1] - 2]
            if kind == "tree":
                collision = {"shape": "ellipse", "center": [size[0] // 2, size[1] - 7], "radii": [7, 4]}
            elif kind == "magic_node":
                collision = {"shape": "ellipse", "center": [size[0] // 2, size[1] - 6], "radii": [11, 5]}
            else:
                collision = {"shape": "ellipse", "center": [size[0] // 2, size[1] - 6], "radii": [10, 4]}
            metadata = {
                "file": f"sprites/{name}.png", "size": list(size), "pivot": pivot,
                "collision": collision, "kind": kind, "region": "tier2",
                "resource": resource, "state": state,
                "paired_asset": depleted if state == "active" else active,
                "sort_mode": "foot_y",
            }
            manifest["assets"][name] = metadata
            index["assets"][name] = {
                "file": f"{name}.idx8", "width": size[0], "height": size[1],
                "bytes": size[0] * size[1],
            }
            preview.alpha_composite(native, (column * 56 + (56-size[0])//2,
                                              row * 64 + 62 - size[1]))

    (PACK / "assets.json").write_text(json.dumps(manifest, indent=2) + "\n")
    (PACK / "rgb565" / "index.json").write_text(json.dumps(index, indent=2) + "\n")
    preview.save(PACK / "previews" / "tier2_resource_nodes_native.png")
    preview.resize((896, 512), Image.Resampling.NEAREST).save(PACK / "previews" / "tier2_resource_nodes_4x.png")
    print("Exported four tier-2 resource nodes and their depleted states.")


if __name__ == "__main__":
    main()
