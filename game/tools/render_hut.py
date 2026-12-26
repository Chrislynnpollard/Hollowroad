#!/usr/bin/env python3
"""Validate and export the landscape hut from the shared C++ renderer."""
from pathlib import Path
import json
import re
import subprocess
import tempfile
from PIL import Image

ROOT=Path(__file__).resolve().parents[1]
DEST=ROOT/'assets/woodland/previews/hut'

def main():
    DEST.mkdir(parents=True,exist_ok=True)
    # Use the installed renderer's actual 5x7 font, rather than approximating UI text.
    font_path=ROOT.parents[1]/'projects/cardputer-wardriver/.pio/libdeps/cardputer-hollowroad/M5GFX/src/lgfx/Fonts/glcdfont.h'
    font_source=font_path.read_text().split('PROGMEM = {',1)[1].split('};',1)[0]
    font_source=re.sub(r'//[^\n]*','',font_source)
    glyphs=[int(value,16) for value in re.findall(r'0x[0-9a-fA-F]+',font_source)]
    with tempfile.TemporaryDirectory(prefix='hut-preview-') as temporary:
        work=Path(temporary)
        for name,flags in [('cardputer',['-DCARDPUTER_HOLLOWROAD']),('simulator',[])]:
            subprocess.run(['g++','-std=c++17','-O2',*flags,str(ROOT/'tests/test_hut_runtime.cpp'),'-o',str(work/name)],check=True)
            subprocess.run([str(work/name),str(work/(name+'-frames'))],check=True)
        frames=[]
        for path in sorted((work/'cardputer-frames').glob('hut_*.rgb565')):
            data=path.read_bytes();colors=[int.from_bytes(data[i:i+2],'big') for i in range(0,len(data),2)]
            im=Image.new('RGB',(240,135));im.putdata([((c>>11)*255//31,((c>>5)&63)*255//63,(c&31)*255//31) for c in colors])
            for command in json.loads(path.with_suffix('.rgb565.json').read_text()):
                color=command['color'];rgb=((color>>11)*255//31,((color>>5)&63)*255//63,(color&31)*255//31)
                for index,char in enumerate(command['text']):
                    for col in range(5):
                        bits=glyphs[ord(char)*5+col]
                        for row in range(8):
                            x=command['x']+index*6+col;y=command['y']+row
                            if bits&(1<<row) and 0<=x<240 and 0<=y<135:im.putpixel((x,y),rgb)
            frames.append(im)
        frames[5].save(DEST/'native.png')
        frames[5].resize((960,540),Image.Resampling.NEAREST).save(DEST/'preview.png')
        large=[im.resize((720,405),Image.Resampling.NEAREST) for im in frames]
        large[0].save(DEST/'trading.gif',save_all=True,append_images=large[1:],duration=100,loop=0)
    print(DEST)

if __name__=='__main__':main()
