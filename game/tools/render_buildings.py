#!/usr/bin/env python3
"""Capture buildings through the actual 240x135 firmware renderer."""
from pathlib import Path
import subprocess
import tempfile
from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[1]
NAMES = ('Home workshop', 'Oldwood Inn', 'Fernwater Inn', 'Rootbound shelter',
         'Mosswatch shelter', 'Waystone shelter', 'Sunward smallholding',
         'Stonebloom workshop', 'Quarry workshop')

def main():
    destination = ROOT/'assets/woodland/previews/buildings'
    destination.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='hr-building-preview-') as directory:
        work = Path(directory)
        subprocess.run(['g++', '-std=c++17', '-O1', str(ROOT/'tests/test_buildings_runtime.cpp'),
                        '-o', str(work/'render')], check=True)
        subprocess.run([str(work/'render'), str(work/'frames')], check=True)
        sheet = Image.new('RGB', (720,489), '#151c19')
        labels = ImageDraw.Draw(sheet)
        for n, name in enumerate(NAMES):
            data = (work/'frames'/f'{n}.rgb565').read_bytes()
            assert len(data) == 240*135*2
            colors = [int.from_bytes(data[i:i+2], 'big') for i in range(0,len(data),2)]
            image = Image.new('RGB', (240,135))
            image.putdata([((c>>11)*255//31, ((c>>5)&63)*255//63, (c&31)*255//31) for c in colors])
            image.save(destination/f'screen_{n}.png')
            x,y = n%3*240,n//3*163
            sheet.paste(image,(x,y+24));labels.text((x+6,y+6),name,fill='white')
        sheet.resize((1440,978),Image.Resampling.NEAREST).save(destination/'screens.png')
    print(destination/'screens.png')

if __name__ == '__main__':
    main()
