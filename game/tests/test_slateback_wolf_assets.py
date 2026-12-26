import json
from pathlib import Path
import unittest

from PIL import Image


ROOT = Path(__file__).resolve().parents[1]
PACK = ROOT / "assets" / "woodland"


class SlatebackWolfAssetTests(unittest.TestCase):
    def test_complete_directional_animation_set(self):
        manifest = json.loads((PACK / "assets.json").read_text())["assets"]
        for direction in ("north", "east", "south", "west"):
            for state in ("idle", "walk", "bite"):
                name = f"slateback_wolf_{direction}_{state}"
                metadata = manifest[name]
                self.assertEqual((metadata["enemy"], metadata["region"]), ("slateback_wolf", "tier2"))
                image = Image.open(PACK / metadata["file"]).convert("RGBA")
                self.assertEqual(image.size, (40, 40))
                self.assertIsNotNone(image.getchannel("A").getbbox())
                self.assertLess(image.getchannel("A").getextrema()[0], 255)


if __name__ == "__main__":
    unittest.main()
