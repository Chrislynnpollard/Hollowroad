import json
from pathlib import Path
import unittest

from PIL import Image


ROOT = Path(__file__).resolve().parents[1]
PACK = ROOT / "assets" / "woodland"


class Tier2ResourceAssetTests(unittest.TestCase):
    def test_nodes_have_active_and_depleted_production_assets(self):
        pairs = (("windpine", "windpine_stump"), ("slate_oak", "slate_oak_stump"),
                 ("upland_herbs", "upland_herbs_picked"),
                 ("tier2_runestone", "tier2_runestone_chipped"))
        manifest = json.loads((PACK / "assets.json").read_text())["assets"]
        for active, depleted in pairs:
            self.assertEqual(manifest[active]["paired_asset"], depleted)
            self.assertEqual(manifest[depleted]["paired_asset"], active)
            self.assertEqual((manifest[active]["state"], manifest[depleted]["state"]),
                             ("active", "depleted"))
            for name in (active, depleted):
                self.assertEqual(manifest[name]["region"], "tier2")
                image = Image.open(PACK / manifest[name]["file"]).convert("RGBA")
                self.assertIsNotNone(image.getchannel("A").getbbox())
                self.assertLess(image.getchannel("A").getextrema()[0], 255)
                self.assertLessEqual(manifest[name]["collision"]["radii"][0], 11)


if __name__ == "__main__":
    unittest.main()
