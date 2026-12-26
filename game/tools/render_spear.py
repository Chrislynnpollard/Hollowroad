#!/usr/bin/env python3
"""Run spear integration checks in the Cardputer host profile and export firmware-rendered poses."""
from pathlib import Path
import subprocess
import tempfile
from PIL import Image,ImageDraw
ROOT=Path(__file__).resolve().parents[1]
OUTPUT=ROOT/'assets/woodland/previews/spear'
with tempfile.TemporaryDirectory(prefix='spear-tests-') as temporary:
    for name,flags in [('cardputer',['-DCARDPUTER_HOLLOWROAD'])]:
        binary=Path(temporary)/name
        subprocess.run(['g++','-std=c++17','-O1',*flags,str(ROOT/'tests/test_spear_runtime.cpp'),'-o',str(binary)],check=True)
        subprocess.run([str(binary),*([str(OUTPUT)] if name=='cardputer' else [])],check=True)
    result=Image.new('RGB',(960,880),'#182820')
    for pose,label in [(0,'IDLE'),(1,'THRUST')]:
        im=Image.open(OUTPUT/f'spear_{pose}.ppm').crop((0,10,240,115)).resize((960,420),Image.Resampling.NEAREST)
        result.paste(im,(0,pose*440+20));ImageDraw.Draw(result).text((12,pose*440+6),label,fill='white')
        (OUTPUT/f'spear_{pose}.ppm').unlink()
    result.save(OUTPUT/'bramble_spear.png')
print(OUTPUT/'bramble_spear.png')
