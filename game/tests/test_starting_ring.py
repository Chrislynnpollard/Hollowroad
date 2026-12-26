"""Protect district variety and stable runtime slots during map rebuilds."""
import itertools
import json
import unittest
from pathlib import Path

MAPS=Path(__file__).resolve().parents[1]/'assets/woodland/maps'

def read(name):return json.loads((MAPS/f'{name}.json').read_text())

class StartingRingTest(unittest.TestCase):
    def test_distinct_districts_keep_stable_slots_and_open_edges(self):
        base=read('woodland_field')
        ids=[p['id'] for p in base['objects']]
        forests=[]
        for name in read('tier1_districts'):
            world=read(name)
            self.assertEqual([p['id'] for p in world['objects']],ids)
            self.assertEqual(len(world['tile_ids']),48*48)
            self.assertEqual(len(world['encounter_markers']),8)
            self.assertEqual(len(world['bank_chests']),4)
            self.assertEqual([world['tile_ids'][i] for i in [17,47*48+17,10*48,10*48+47]], [9,9,14,14])
            forest={(p['x'],p['y']) for p in world['objects']
                    if not p.get('disabled') and 40<p['x']<728 and 40<p['y']<728
                    and p['asset'].startswith(('fir_','birch_','tree_dead','gloam_pine'))}
            self.assertGreater(len(forest),40)
            forests.append(forest)
        # A copied field with palette swaps must not pass as a distinct forest.
        for first,second in itertools.combinations(forests,2):
            self.assertLess(len(first & second)/min(len(first),len(second)),.25)

    def test_home_collision_export_omits_retired_trees(self):
        world=read('woodland_roads')
        disabled={p['id'] for p in world['objects'] if p.get('disabled')}
        shapes={s['object'] for s in read('collisions')['shapes']}
        self.assertTrue(disabled)
        self.assertFalse(disabled & shapes)
        self.assertEqual(world['spawn'],read('woodland_field')['spawn'])

if __name__=='__main__':unittest.main()
