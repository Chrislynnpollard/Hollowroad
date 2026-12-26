#!/usr/bin/env python3
"""Render home and its eight neighbors from production map/asset data."""
import subprocess
import sys
from pathlib import Path
from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[1]
NAMES = ('mosswatch_hollow','oldwood_approach','waystone_grove',
         'rootbound_trail','woodland_roads','fernwater_crossing',
         'bramble_den','sunward_path','stonebloom_clearing')

def main():
    atlas = Image.new('RGB',(1152,1224),'#171e18')
    draw = ImageDraw.Draw(atlas)
    for i,name in enumerate(NAMES):
        subprocess.run([sys.executable,str(ROOT/'tools/render_woodland_map.py'),
                        '--map',name],check=True,cwd=ROOT)
        filename = 'map_expanded' if name=='woodland_roads' else name
        art = Image.open(ROOT/f'assets/woodland/previews/{filename}.png')
        atlas.paste(art.resize((384,384),Image.Resampling.NEAREST),
                    ((i%3)*384,(i//3)*408+24))
        draw.text(((i%3)*384+8,(i//3)*408+6),name.replace('_',' '),fill='white')
    path=ROOT/'assets/woodland/previews/starting_ring.png'
    atlas.save(path)
    print(path)

if __name__=='__main__':main()
