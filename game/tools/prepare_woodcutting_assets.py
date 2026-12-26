#!/usr/bin/env python3
"""Export the axe and firewood bundle at native size and locked palette."""
import json
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
PACK = ROOT / "assets" / "woodland"
source = Image.open(PACK / "source" / "woodcutting_source.png").convert("RGBA")
manifest = json.loads((PACK / "assets.json").read_text())
index = json.loads((PACK / "rgb565" / "index.json").read_text())
palette = [tuple(bytes.fromhex(c[1:])) for c in json.loads((PACK / "palette.json").read_text())["colors"]]
preview = Image.new("RGBA", (32,16), palette[36] + (255,))

for column, name in enumerate(("wood_axe", "firewood_logs")):
    cell = source.crop((column * source.width//2, 0, (column+1)*source.width//2, source.height))
    bounds = cell.getchannel("A").point(lambda a: 255 if a >= 48 else 0).getbbox()
    crop = cell.crop(bounds)
    crop.thumbnail((15,15), Image.Resampling.NEAREST)
    canvas = Image.new("RGBA", (16,16))
    canvas.alpha_composite(crop, ((16-crop.width)//2, 15-crop.height))
    ids=[]
    for r,g,b,a in canvas.getdata():
        ids.append(0 if a < 72 else min(range(1,64), key=lambda i: sum((v-c)**2 for v,c in zip((r,g,b),palette[i]))))
    native=Image.new("RGBA",(16,16))
    native.putdata([palette[i]+(255 if i else 0,) for i in ids])
    native.save(PACK / "sprites" / f"{name}.png")
    payload=bytes(ids); (PACK / "rgb565" / f"{name}.idx8").write_bytes(payload)
    manifest["assets"][name]={"file":f"sprites/{name}.png","size":[16,16],"pivot":[8,14],"kind":"item","sort_mode":"foot_y"}
    index["assets"][name]={"file":f"{name}.idx8","width":16,"height":16,"bytes":len(payload)}
    preview.alpha_composite(native,(column*16,0))

(PACK / "assets.json").write_text(json.dumps(manifest,indent=2)+"\n")
(PACK / "rgb565" / "index.json").write_text(json.dumps(index,indent=2)+"\n")
preview.save(PACK / "previews" / "woodcutting_native.png")
preview.resize((256,128),Image.Resampling.NEAREST).save(PACK / "previews" / "woodcutting_8x.png")
print("Exported native axe and firewood assets.")
