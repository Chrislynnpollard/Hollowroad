"""Protect native source, stable asset IDs, and the shared woodland palette."""
import json
from pathlib import Path
import unittest
from PIL import Image

ROOT=Path(__file__).resolve().parents[1]
PACK=ROOT/'assets/woodland'

class NightAssetTests(unittest.TestCase):
    def test_source_round_trip_and_frame_registration(self):
        source=json.loads((PACK/'source/night_lights.json').read_text())
        manifest=json.loads((PACK/'assets.json').read_text())['assets']
        index=json.loads((PACK/'rgb565/index.json').read_text())['assets']
        palette=[tuple(bytes.fromhex(c[1:])) for c in json.loads((PACK/'palette.json').read_text())['colors']]
        for name,meta in source['assets'].items():
            with self.subTest(name=name):
                payload=bytes(source['palette_indices'][c] for row in meta['rows'] for c in row)
                self.assertEqual(payload,(PACK/'rgb565'/index[name]['file']).read_bytes())
                image=Image.open(PACK/manifest[name]['file']).convert('RGBA')
                self.assertEqual(image.size,tuple(meta['size']))
                self.assertEqual(image.tobytes(),bytes(c for i in payload for c in palette[i]+(255 if i else 0,)))
                self.assertTrue(any(payload));self.assertIn(0,payload)
                self.assertLess(max(payload),64)
                self.assertEqual(manifest[name]['pivot'],meta['pivot'])
                family=name.split('_')[1]
                self.assertEqual(manifest[name]['frame_ms'],source['frame_ms'].get(family,0))
        for family in ('torch','campfire','lantern'):
            frames=[(PACK/'rgb565'/f'night_{family}_{i}.idx8').read_bytes() for i in range(4)]
            self.assertEqual(len(set(frames)),4)

if __name__=='__main__':unittest.main()
