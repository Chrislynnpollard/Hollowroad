import json
from pathlib import Path
import unittest

from PIL import Image


ROOT = Path(__file__).resolve().parents[1]
PACK = ROOT / "assets" / "woodland"


class Tier2EnemyLootAssetTests(unittest.TestCase):
    def test_all_enemy_loot_is_transparent_and_palette_locked(self):
        names = ("boar_hide", "boar_tusk", "slateback_pelt", "wolf_fangs",
                 "carrion_feathers", "equip_rare_ivory_goreblade")
        manifest = json.loads((PACK / "assets.json").read_text())["assets"]
        palette = {tuple(bytes.fromhex(color[1:]))
                   for color in json.loads((PACK / "palette.json").read_text())["colors"]}
        for name in names:
            metadata = manifest[name]
            self.assertEqual(metadata["region"], "tier2")
            image = Image.open(PACK / metadata["file"]).convert("RGBA")
            self.assertEqual(image.size, (24, 24))
            self.assertIsNotNone(image.getchannel("A").getbbox())
            self.assertLess(image.getchannel("A").getextrema()[0], 255)
            self.assertTrue(all((red, green, blue) in palette for red, green, blue, alpha in image.getdata() if alpha))
        self.assertEqual(manifest["equip_rare_ivory_goreblade"]["rarity"], "boss")


if __name__ == "__main__":
    unittest.main()
