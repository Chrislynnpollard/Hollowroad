"""Check native direction assets and their authored world placements."""
import json
from pathlib import Path
import unittest
from PIL import Image

PACK=Path(__file__).resolve().parents[1]/'assets/woodland'


class PropVariantTests(unittest.TestCase):
    def test_mirrored_shapes_and_palette_locked_exports(self):
        manifest=json.loads((PACK/'assets.json').read_text())['assets']
        index=json.loads((PACK/'rgb565/index.json').read_text())['assets']
        palette=[tuple(bytes.fromhex(c[1:])) for c in json.loads((PACK/'palette.json').read_text())['colors']]
        for family in ('fence_broken','fallen_log'):
            for source,mirror in ((family,family+'_reverse'),(family+'_nw_se',family+'_ne_sw')):
                a,b=manifest[source],manifest[mirror]
                self.assertEqual(a['size'],b['size'])
                self.assertEqual(a['pivot'][0]+b['pivot'][0],a['size'][0]-1)
                self.assertEqual(a['collision']['center'][0]+b['collision']['center'][0],a['size'][0]-1)
                self.assertEqual(a['collision']['radii'],b['collision']['radii'])
            for suffix in ('_reverse','_nw_se','_ne_sw'):
                name=family+suffix; meta=manifest[name]; info=index[name]
                image=Image.open(PACK/meta['file']).convert('RGBA')
                data=(PACK/'rgb565'/info['file']).read_bytes()
                self.assertEqual(len(data),image.width*image.height)
                self.assertTrue(set(data)<set(range(64)))
                self.assertEqual(image.tobytes(),bytes(v for i in data for v in (*palette[i],255 if i else 0)))
                self.assertIsNotNone(image.getchannel('A').getbbox())
                self.assertEqual(meta['family'],family)
            self.assertGreater(manifest[family+'_nw_se']['size'][1],manifest[family+'_nw_se']['size'][0])

    def test_placement_varies_by_boundary_and_district(self):
        maps=PACK/'maps'
        home=json.loads((maps/'woodland_roads.json').read_text())
        props={a['id']:a for a in home['objects']}
        self.assertEqual(props['prop_070']['asset'],'fence_broken_nw_se')
        self.assertEqual(props['prop_072']['asset'],'fence_broken_ne_sw')
        districts=json.loads((maps/'tier1_districts.json').read_text())
        logs=set()
        for name in districts:
            world=json.loads((maps/(name+'.json')).read_text())
            self.assertEqual(len(world['objects']),301)
            logs.update(a['asset'] for a in world['objects'] if a['asset'].startswith('fallen_log'))
        self.assertGreaterEqual(len(logs),4)


if __name__=='__main__':
    unittest.main()
