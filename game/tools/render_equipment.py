#!/usr/bin/env python3
"""Render every wearable/held item through the actual C++ hero drawing code."""
import argparse
from pathlib import Path
import subprocess
import tempfile

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[1]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', type=Path, default=ROOT / 'assets/woodland/previews/equipment')
    parser.add_argument("--group", action="append", help="Only export selected catalog groups (repeatable)")
    parser.add_argument("--case", action="append", help="Only export selected outfit names (repeatable)")
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='idleatom-equipment-') as temporary:
        work = Path(temporary)
        binary = work / 'render'
        subprocess.run(['g++', '-std=c++17', '-O2', str(ROOT / 'tools/render_equipment.cpp'), '-o', str(binary)], check=True)
        subprocess.run([str(binary), str(work)], check=True)
        groups = {}
        for line in (work / 'catalog.tsv').read_text().splitlines():
            group, name = line.split('\t')
            if not args.case or name in args.case:
                groups.setdefault(group, []).append(name)
        for group, names in groups.items():
            if args.group and group not in args.group:
                continue
            # 2x native pixels; each facing has idle and action side by side.
            sheet = Image.new('RGB', (180 + 8*128, 30 + len(names)*136), '#20282b')
            draw = ImageDraw.Draw(sheet)
            for direction, label in enumerate(('NORTH', 'EAST', 'SOUTH', 'WEST')):
                draw.text((184+direction*256, 8), label+' idle / action', fill='white')
            for row, name in enumerate(names):
                y = 30 + row*136
                draw.text((6, y+54), name.replace('_', ' '), fill='white')
                for direction in range(4):
                    for pose in range(2):
                        with Image.open(work / f'{name}_{direction}_{pose}.ppm') as frame:
                            sheet.paste(frame.resize((128,128), Image.Resampling.NEAREST), (180+(direction*2+pose)*128, y))
            destination = args.output / f'{group}.png'
            sheet.save(destination)
            print(destination)


if __name__ == '__main__':
    main()
