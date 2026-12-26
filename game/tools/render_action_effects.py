#!/usr/bin/env python3
"""Render deterministic action-effect samples through the firmware drawing code."""
from pathlib import Path
import subprocess
import tempfile
from PIL import Image, ImageDraw

ROOT=Path(__file__).resolve().parents[1]
def main():
    destination=ROOT/'assets/woodland/previews/actions'
    destination.mkdir(parents=True,exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='hr-actions-') as directory:
        work=Path(directory)
        subprocess.run(['g++','-std=c++17','-O1',str(ROOT/'tests/test_action_effects.cpp'),'-o',str(work/'render')],check=True)
        subprocess.run([str(work/'render'),str(work/'frames')],check=True)
        frames=[]
        for phase in range(3):
            sheet=Image.new('RGB',(640,150),'#151c19');labels=ImageDraw.Draw(sheet)
            for kind,name in enumerate(('Wood chips','Rune sparks','Leaves','Melee hit','Defeat'),1):
                data=(work/'frames'/f'{kind}_{phase}.rgb565').read_bytes()
                pixels=[int.from_bytes(data[i:i+2],'big') for i in range(0,len(data),2)]
                im=Image.new('RGB',(240,135))
                im.putdata([((c>>11)*255//31,((c>>5)&63)*255//63,(c&31)*255//31) for c in pixels])
                sheet.paste(im.crop((88,41,152,101)).resize((128,120),Image.Resampling.NEAREST),((kind-1)*128,30))
                labels.text(((kind-1)*128+8,8),name,fill='white')
            frames.append(sheet)
        frames[1].save(destination/'effects.png')
        frames[0].save(destination/'effects.gif',save_all=True,append_images=frames[1:],duration=180,loop=0)
    print(destination/'effects.gif')
if __name__=='__main__':main()
