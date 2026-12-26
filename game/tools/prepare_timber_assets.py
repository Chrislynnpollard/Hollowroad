#!/usr/bin/env python3
"""Tint the existing firewood icon for the three higher-tier tree products."""
import json
from pathlib import Path
from PIL import Image

PACK = Path(__file__).resolve().parents[1] / "assets/woodland"


def main():
    manifest = json.loads((PACK / "assets.json").read_text())
    index = json.loads((PACK / "rgb565/index.json").read_text())
    palette = [tuple(bytes.fromhex(c[1:])) for c in json.loads((PACK / "palette.json").read_text())["colors"]]
    source = index["assets"]["firewood_logs"]
    pixels = (PACK / "rgb565" / source["file"]).read_bytes()
    for name, tint in (("oak", (1.12, 1.05, .86)), ("maple", (1.24, .91, .80)),
                       ("yew", (.72, .89, .78))):
        colors = {0: 0}
        for color in set(pixels) - {0}:
            target = tuple(min(255, round(value * scale)) for value, scale in zip(palette[color], tint))
            colors[color] = min(range(1, len(palette)),
                                key=lambda i: sum((a-b)**2 for a, b in zip(palette[i], target)))
        data = bytes(colors[color] for color in pixels)
        asset = f"item_{name}_log"
        image = Image.new("RGBA", (source["width"], source["height"]))
        image.putdata([palette[color] + (255 if color else 0,) for color in data])
        image.save(PACK / f"sprites/{asset}.png")
        (PACK / f"rgb565/{asset}.idx8").write_bytes(data)
        manifest["assets"][asset] = {**manifest["assets"]["firewood_logs"], "file": f"sprites/{asset}.png"}
        index["assets"][asset] = {**source, "file": f"{asset}.idx8"}
    for path, document in (("assets.json", manifest), ("rgb565/index.json", index)):
        (PACK / path).write_text(json.dumps(document, indent=2) + "\n")


if __name__ == "__main__":
    main()
