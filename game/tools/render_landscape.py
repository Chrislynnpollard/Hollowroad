#!/usr/bin/env python3
"""Capture regional artwork through the actual 240x135 firmware renderer."""
from pathlib import Path
import subprocess
import tempfile
from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[1]
NAMES = ('Home', 'Fernwater Crossing', 'Oldwood Approach', 'Rootbound Trail',
         'Sagewater Hollow', 'Cinderwatch Corner', 'Frostroot Watch', 'Stonebloom Heights')

def main():
    destination = ROOT/'assets/woodland/previews/landscape'
    destination.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='hr-landscape-preview-') as directory:
        work = Path(directory)
        subprocess.run(['g++', '-std=c++17', '-O1', str(ROOT/'tests/test_landscape_runtime.cpp'),
                        '-o', str(work/'render')], check=True)
        subprocess.run([str(work/'render'), str(work/'frames')], check=True)
        sheet = Image.new('RGB', (960,326), '#151c19')
        labels = ImageDraw.Draw(sheet)
        for n, name in enumerate(NAMES):
            data = (work/'frames'/f'{n}.rgb565').read_bytes()
            assert len(data) == 240*135*2
            colors = [int.from_bytes(data[i:i+2], 'big') for i in range(0,len(data),2)]
            image = Image.new('RGB', (240,135))
            image.putdata([((c>>11)*255//31, ((c>>5)&63)*255//63, (c&31)*255//31) for c in colors])
            image.save(destination/f'screen_{n}.png')
            x,y = n%4*240,n//4*163
            sheet.paste(image,(x,y+24));labels.text((x+6,y+6),name,fill='white')
        sheet.resize((1920,652),Image.Resampling.NEAREST).save(destination/'screens.png')
    print(destination/'screens.png')

if __name__ == '__main__':
    main()
