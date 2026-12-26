"""Scenic generation must preserve authored save identities and road masks."""
import copy
import json
from pathlib import Path
import sys
import unittest
sys.path.insert(0, str(Path(__file__).resolve().parents[1]/'tools'))
from landscape import PACK, PROFILES, compose, visual_tree

class LandscapeTests(unittest.TestCase):
    def test_deterministic_profiles_preserve_identity(self):
        profiles=json.loads(PROFILES.read_text())
        self.assertEqual(len(profiles),49)
        for name in profiles:
            source=json.loads((PACK/'maps'/f'{name}.json').read_text())
            first=copy.deepcopy(source);second=copy.deepcopy(source)
            tiles=compose(first,name)
            self.assertEqual(tiles,compose(second,name))
            self.assertEqual(first,second)
            self.assertEqual(first['tile_ids'],source['tile_ids'])
            self.assertEqual([(o['id'],o.get('disabled')) for o in first['objects'][:len(source['objects'])]],
                             [(o['id'],o.get('disabled')) for o in source['objects']])
            for old,new in zip(source['objects'],first['objects']):
                if old.get('landmark')!='old_shelter':self.assertEqual(old['asset'],new['asset'])
            self.assertTrue(all(0<=t<64 for t in tiles))
            for i,t in enumerate(source['tile_ids']):
                if 4<=t<20:self.assertIn(tiles[i],(t,48+t-4))

    def test_buildings_append_without_reusing_saved_resource_slots(self):
        profiles=json.loads((PACK/'maps/building_profiles.json').read_text())
        additions=0
        for name,plan in profiles.items():
            world=json.loads((PACK/'maps'/f'{name}.json').read_text())
            original=len(world['objects'])
            compose(world,name)
            expected=plan.get('add',[])
            self.assertEqual(len(world['objects']),original+len(expected))
            self.assertLessEqual(len(world['objects']),384)
            for offset,building in enumerate(expected):
                prop=world['objects'][original+offset]
                self.assertEqual(prop['id'],f'prop_{original+offset:03d}')
                self.assertEqual((prop['asset'],prop['x'],prop['y']),
                                 (building['asset'],building['x'],building['y']))
            compose(world,name)
            self.assertEqual(len(world['objects']),original+len(expected))
            additions+=len(expected)
        self.assertEqual(additions,7)

    def test_every_harvesting_family_has_two_new_silhouettes(self):
        for tier,family in enumerate(('tree_dead','fir_sparse','birch_sapling','fir_dense')):
            variants={visual_tree(family,x*16,0,0) for x in range(5)}
            self.assertEqual(variants,{family,f'landscape_tree_{tier}_0',f'landscape_tree_{tier}_1'})
        self.assertEqual(visual_tree('rune_stone_moss',48,0,0),'rune_stone_moss')

if __name__=='__main__':unittest.main()
