import json
from pathlib import Path
import unittest

from PIL import Image


ROOT = Path(__file__).resolve().parents[1]
PACK = ROOT / "assets" / "woodland"


class Tier2TerrainTests(unittest.TestCase):
    def test_complete_opaque_tileset_and_matching_road_mouths(self):
        manifest = json.loads((PACK / "assets.json").read_text())["assets"]
        index = json.loads((PACK / "rgb565" / "index.json").read_text())["assets"]
        tiles = []
        for number in range(24):
            name = f"tier2_tile_{number:02}"
            self.assertEqual(manifest[name]["region"], "tier2")
            self.assertEqual(index[name]["bytes"], 256)
            image = Image.open(PACK / manifest[name]["file"]).convert("RGBA")
            self.assertEqual(image.size, (16, 16))
            self.assertEqual(image.getchannel("A").getextrema(), (255, 255))
            tiles.append(image)

        ground = tiles[0].getpixel((0, 0))
        for mask in range(16):
            image = tiles[mask + 4]
            north = any(image.getpixel((x, 0)) != ground for x in range(4, 12))
            east = any(image.getpixel((15, y)) != ground for y in range(4, 12))
            south = any(image.getpixel((x, 15)) != ground for x in range(4, 12))
            west = any(image.getpixel((0, y)) != ground for y in range(4, 12))
            self.assertEqual((north, east, south, west), tuple(bool(mask & bit) for bit in (1, 2, 4, 8)))

    def test_tiled_descriptor_marks_the_second_chunk_ring(self):
        tileset = json.loads((PACK / "tilesets" / "tier2_upland.tsj").read_text())
        properties = {item["name"]: item["value"] for item in tileset["properties"]}
        self.assertEqual((tileset["tilecount"], tileset["columns"]), (24, 8))
        self.assertEqual(properties["biome_tier"], 2)
        self.assertEqual(properties["chunk_ring_rule"], "max(abs(x),abs(y)) == 2")


if __name__ == "__main__":
    unittest.main()
