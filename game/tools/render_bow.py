#!/usr/bin/env python3
"""Test and preview the shared bow renderer at native Cardputer resolution."""
from pathlib import Path
import subprocess
import tempfile
from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[1]
DEST = ROOT / 'assets/woodland/previews/bow'

def read_frame(path):
    data = path.read_bytes()
    colors = [int.from_bytes(data[i:i+2], 'big') for i in range(0, len(data), 2)]
    image = Image.new('RGB', (240, 135))
    image.putdata([((c >> 11)*255//31, ((c >> 5)&63)*255//63, (c&31)*255//31) for c in colors])
    return image

def main():
    DEST.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='bow-runtime-') as temporary:
        work = Path(temporary)
        for target, flags in [('cardputer', ['-DCARDPUTER_HOLLOWROAD']), ('simulator', [])]:
            binary = work / target
            subprocess.run(['g++', '-std=c++17', '-O2', *flags,
                            str(ROOT/'tests/test_bow_runtime.cpp'), '-o', str(binary)], check=True)
            subprocess.run([str(binary), str(work/(target+'-frames'))], check=True)
        sheet = Image.new('RGB', (960, 4*190), '#18201b')
        labels = ['North', 'East', 'South', 'West']
        for facing, label in enumerate(labels):
            frames = [read_frame(p) for p in sorted((work/'cardputer-frames').glob(f'bow_{facing}_*.rgb565'))]
            large = [im.resize((720, 405), Image.Resampling.NEAREST) for im in frames]
            large[0].save(DEST/(label.lower()+'.gif'), save_all=True, append_images=large[1:],
                          duration=[40]*23+[360], loop=0)
            for column, (index, phase) in enumerate([(0,'Nock'),(4,'Draw'),(10,'Flight'),(16,'Impact')]):
                # Crop the action area, retaining the entire arrow trajectory.
                crop = frames[index].crop((60,35,180,110)).resize((240,150),Image.Resampling.NEAREST)
                sheet.paste(crop,(column*240,facing*190+30))
                ImageDraw.Draw(sheet).text((column*240+8,facing*190+8),f'{label}: {phase}',fill='#eed28b')
        sheet.save(DEST/'contact.png')
    print(DEST)

if __name__ == '__main__':
    main()
