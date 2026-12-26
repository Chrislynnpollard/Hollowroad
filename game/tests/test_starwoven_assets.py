"""Starwoven remains distinct at device color depth without changing attachment masks."""
import json
from pathlib import Path
import unittest
from PIL import Image

PACK=Path(__file__).resolve().parents[1]/'assets/woodland'

class StarwovenAssets(unittest.TestCase):
    def test_generated_layers_preserve_masks_and_palette(self):
        index=json.loads((PACK/'rgb565/index.json').read_text())['assets']
        manifest=json.loads((PACK/'assets.json').read_text())['assets']
        palette=[tuple(bytes.fromhex(c[1:])) for c in json.loads((PACK/'palette.json').read_text())['colors']]
        layout=json.loads((PACK/'source/starwoven/layout.json').read_text())
        for row,names in enumerate(layout):
            part=['hood','robes','leggings'][row]
            for col,base in enumerate(names):
                target='item_starwoven_'+part if col==0 else 'equip_starwoven_'+part+'_'+'_'.join(base.split('_')[-2:])
                with self.subTest(target=target):
                    original=(PACK/'rgb565'/index[base]['file']).read_bytes()
                    data=(PACK/'rgb565'/index[target]['file']).read_bytes()
                    self.assertEqual(len(original),len(data))
                    self.assertEqual([bool(c) for c in original],[bool(c) for c in data])
                    self.assertEqual(manifest[base]['pivot'],manifest[target]['pivot'])
                    self.assertTrue(all(c<64 for c in data))
                    rgba=list(Image.open(PACK/manifest[target]['file']).convert('RGBA').getdata())
                    self.assertEqual(rgba,[palette[c]+(255 if c else 0,) for c in data])
                    # RGB332 is the Cardputer's restricted framebuffer palette.
                    def color(c):
                        r,g,b=palette[c]
                        return (r>>5,g>>5,b>>6)
                    changed=sum(color(a)!=color(b) for a,b in zip(original,data) if a)
                    self.assertGreater(changed,sum(bool(c) for c in original)*.3)

if __name__=='__main__':unittest.main()
