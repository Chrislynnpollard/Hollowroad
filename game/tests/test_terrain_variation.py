"""Texture variety must not change tile meaning or create connection seams."""
import json
import sys
import unittest
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
from landscape import PACK,THEMES,cell_hash,tile_asset

class TerrainVariationTests(unittest.TestCase):
    def test_tree_style_variants_preserve_palette_pixels_and_roots(self):
        manifest=json.loads((PACK/'assets.json').read_text())['assets']
        for tier,family in enumerate(('tree_dead','fir_sparse','birch_sapling','fir_dense')):
            for variant,suffix in enumerate(('a','b')):
                name=f'landscape_tree_{tier}_{variant}'
                self.assertEqual(manifest[name]['size'],[32,48])
                self.assertEqual(manifest[name]['pivot'],[16,46])
                data=(PACK/f'rgb565/{name}.idx8').read_bytes()
                source=(PACK/f'rgb565/{family}_{suffix}.idx8').read_bytes()
                self.assertEqual(len(data),1536)
                self.assertEqual(set(data),set(source))
                self.assertEqual(sum(bool(c) for c in data),sum(bool(c) for c in source))
                self.assertEqual(data[34*32:],source[34*32:])


    def test_curved_road_mouths_and_connected_surface(self):
        from prepare_landscape_assets import road_pixel
        for mask in (3,6,12,9):
            cells={(x,y) for y in range(16) for x in range(16) if road_pixel(mask,x,y)}
            for bit,edge in ((1,[(q,0) for q in range(16)]),
                             (2,[(15,q) for q in range(16)]),
                             (4,[(q,15) for q in range(16)]),
                             (8,[(0,q) for q in range(16)])):
                self.assertEqual([q for q,xy in enumerate(edge) if xy in cells],
                                 list(range(4,12)) if mask&bit else [])
            visited={next(iter(cells))};pending=list(visited)
            while pending:
                x,y=pending.pop()
                for xy in ((x-1,y),(x+1,y),(x,y-1),(x,y+1)):
                    if xy in cells and xy not in visited:
                        visited.add(xy);pending.append(xy)
            self.assertEqual(visited,cells)
        self.assertFalse(road_pixel(3,4,11))
        self.assertTrue(road_pixel(3,10,5))

    def test_native_variants_and_matching_connection_edges(self):
        for theme in THEMES:
            for tile in range(64):
                variants=[(PACK/'rgb565'/f'landscape_{theme}_{tile:02}{suffix}.idx8').read_bytes()
                          for suffix in ('','_v1','_v2','_v3')]
                self.assertEqual(len(set(variants)),4,(theme,tile))
                for data in variants:
                    self.assertEqual(len(data),256)
                    self.assertTrue(all(0<p<64 for p in data))
                    if 4<=tile<20 or tile>=32:
                        edge=lambda b:b[:16]+b[-16:]+b[::16]+b[15::16]
                        self.assertEqual(edge(data),edge(variants[0]),(theme,tile))

    def test_distribution_and_coordinate_stability(self):
        for seed in (100,170,338,436):
            variants=[cell_hash(x,y,seed)&3 for y in range(48) for x in range(48)]
            for v in range(4):self.assertTrue(450<variants.count(v)<700)
            repeats=sum((cell_hash(x,y,seed)&3)==(cell_hash(x+1,y,seed)&3)
                        for y in range(48) for x in range(47))
            self.assertLess(repeats,48*47*.32)
        # These same coordinate fixtures are checked by the firmware test.
        self.assertEqual(tile_asset('fen',32,17,10,100),'landscape_fen_32_v3')
        self.assertEqual(tile_asset('moss',9,7,31,170),'landscape_moss_09_v2')
        self.assertEqual(tile_asset('ash',48,31,7,338),'landscape_ash_48_v1')

if __name__=='__main__':unittest.main()
