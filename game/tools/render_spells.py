#!/usr/bin/env python3
"""Capture the actual firmware hero/spell animation as GIFs and contact sheets."""
from pathlib import Path
import argparse
import subprocess
import tempfile
from PIL import Image, ImageDraw
from render_gathering import read_frame

ROOT=Path(__file__).resolve().parents[1]

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output',type=Path,default=ROOT/'previews/spells')
    args=parser.parse_args();args.output.mkdir(parents=True,exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='idleatom-spell-preview-') as temp:
        work=Path(temp);binary=work/'render'
        subprocess.run(['g++','-std=c++17','-O2',str(ROOT/'tools/render_spells.cpp'),'-o',str(binary)],check=True)
        subprocess.run([str(binary),str(work/'frames'),str(work/'save.nvs')],check=True,capture_output=True)
        for scene in ('walk','attack','mend','fire'):
            sheet=Image.new('RGB',(222*8,284*4),'#18201b');draw=ImageDraw.Draw(sheet)
            for face,label in enumerate(('north','east','south','west')):
                frames=[read_frame(p) for p in sorted((work/'frames').glob(f'{scene}_{face}_*.rgb565'))]
                large=[im.resize((270,480),Image.Resampling.NEAREST) for im in frames]
                large[0].save(args.output/f'{scene}_{label}.gif',save_all=True,append_images=large[1:],duration=40,loop=0)
                draw.text((8,face*284+5),f'{scene} facing {label}',fill='#eed28b')
                for col,index in enumerate((0,4,9,13,16,20,32,65)):
                    crop=frames[index].crop((12,46,123,176)).resize((222,260),Image.Resampling.NEAREST)
                    sheet.paste(crop,(col*222,face*284+24))
                    draw.text((col*222+166,face*284+8),f'{index*40}ms',fill='white')
            sheet.save(args.output/f'{scene}_contact.png')
    print(args.output)

if __name__=='__main__':main()
