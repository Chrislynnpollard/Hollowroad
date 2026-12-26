import json
from pathlib import Path
import unittest

from PIL import Image


ROOT = Path(__file__).resolve().parents[1]
PACK = ROOT / "assets" / "woodland"


class WhiteTuskAssetTests(unittest.TestCase):
    def test_complete_directional_boss_set(self):
        manifest = json.loads((PACK / "assets.json").read_text())["assets"]
        for direction in ("north", "east", "south", "west"):
            for state in ("idle", "walk", "charge"):
                name = f"white_tusk_{direction}_{state}"
                metadata = manifest[name]
                self.assertEqual((metadata["enemy"], metadata["region"]), ("white_tusk", "tier2"))
                image = Image.open(PACK / metadata["file"]).convert("RGBA")
                self.assertEqual(image.size, (52, 52))
                self.assertIsNotNone(image.getchannel("A").getbbox())
                self.assertLess(image.getchannel("A").getextrema()[0], 255)


if __name__ == "__main__":
    unittest.main()
