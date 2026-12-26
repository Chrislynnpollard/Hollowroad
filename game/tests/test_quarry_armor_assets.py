"""Validate the runtime contract of the completed Quarry Iron artwork pack."""
import json
from pathlib import Path
import unittest

from PIL import Image

PACK = Path(__file__).resolve().parents[1] / 'assets/woodland'


class QuarryArmorAssetsTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.assets = json.loads((PACK/'assets.json').read_text())['assets']
        cls.index = json.loads((PACK/'rgb565/index.json').read_text())['assets']
        cls.palette = [tuple(bytes.fromhex(c[1:])) for c in
                       json.loads((PACK/'palette.json').read_text())['colors']]

    def check_payload(self, name, size, pivot):
        meta = self.assets[name]
        self.assertEqual(meta['size'], list(size))
        self.assertEqual(meta['pivot'], list(pivot))
        with Image.open(PACK/meta['file']) as image:
            image = image.convert('RGBA')
            self.assertEqual(image.size,size)
            self.assertIsNotNone(image.getchannel('A').getbbox())
            data = (PACK/'rgb565'/self.index[name]['file']).read_bytes()
            self.assertEqual(len(data),size[0]*size[1])
            self.assertTrue(all(i<len(self.palette) for i in data))
            self.assertEqual(list(image.getdata()),
                             [self.palette[i]+(255 if i else 0,) for i in data])
            self.assertGreater(sum(i!=0 for i in data),15)
            return image.copy()

    def test_inventory_icons_fit_inside_cells(self):
        silhouettes = []
        for slot in ('helm','mail','greaves'):
            icon = self.check_payload('item_quarry_'+slot,(16,16),(8,14))
            left,top,right,bottom = icon.getchannel('A').getbbox()
            self.assertGreaterEqual(left,1)
            self.assertGreaterEqual(top,1)
            self.assertLessEqual(right,15)
            self.assertLessEqual(bottom,15)
            silhouettes.append(icon.getchannel('A').tobytes())
        self.assertEqual(len(set(silhouettes)),3)

    def test_all_equipment_slots_have_complete_directional_poses(self):
        for slot in ('helm','mail','greaves'):
            for direction in ('north','east','south','west'):
                poses = []
                for state in ('idle','action'):
                    name = f'equip_quarry_{slot}_{direction}_{state}'
                    overlay = self.check_payload(name,(32,32),(16,30))
                    self.assertEqual(self.assets[name]['direction'],direction)
                    self.assertEqual(self.assets[name]['state'],state)
                    base = Image.open(PACK/f'sprites/hero_base_{direction}_{state}.png').convert('RGBA')
                    worn = Image.alpha_composite(base,overlay)
                    self.assertNotEqual(base.tobytes(),worn.tobytes())
                    poses.append(worn.tobytes())
                self.assertNotEqual(*poses)

    def test_layers_stay_in_their_equipment_regions(self):
        for direction in ('north','east','south','west'):
            for state in ('idle','action'):
                for slot,minimum,maximum in (('helm',0,12),('mail',12,24),('greaves',21,29)):
                    with Image.open(PACK/f'sprites/equip_quarry_{slot}_{direction}_{state}.png') as layer:
                        _,top,_,bottom = layer.getchannel('A').getbbox()
                        self.assertGreaterEqual(top,minimum)
                        self.assertLessEqual(bottom,maximum)


if __name__=='__main__': unittest.main()
