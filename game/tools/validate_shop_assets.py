#!/usr/bin/env python3
"""Check new runtime exports against the locked palette and native asset contract."""
import json
from pathlib import Path
from PIL import Image

PACK = Path(__file__).resolve().parents[1]/'assets/woodland'
manifest=json.loads((PACK/'assets.json').read_text())
index=json.loads((PACK/'rgb565/index.json').read_text())
palette=[tuple(bytes.fromhex(c[1:])) for c in json.loads((PACK/'palette.json').read_text())['colors']]
recipes=json.loads((PACK/'shop_sources.json').read_text())['cuts']
for name in recipes:
    meta=manifest['assets'][name]; exported=index['assets'][name]
    image=Image.open(PACK/meta['file']).convert('RGBA')
    assert list(image.size)==meta['size']==[exported['width'],exported['height']]
    ids=(PACK/'rgb565'/exported['file']).read_bytes()
    assert len(ids)==image.width*image.height==exported['bytes']
    assert max(ids)<64 and any(ids)
    for pixel,i in zip(image.getdata(),ids):
        assert pixel==palette[i]+(255 if i else 0,)
    assert all(0<=p<n for p,n in zip(meta['pivot'],meta['size']))
print('PASS: six native assets; exact indexed/PNG equality, locked colors, binary alpha, dimensions and pivots.')
