#!/usr/bin/env python3
"""Compare current map textures with the pre-variation reference crops."""
from pathlib import Path
import subprocess
import sys
from PIL import Image,ImageDraw

ROOT=Path(__file__).resolve().parents[1]
PREVIEWS=ROOT/'assets/woodland/previews'
SCENES=(('woodland_roads','map_expanded',(224,264,480,520)),
        ('fernwater_crossing','fernwater_crossing',(432,256,688,512)),
        ('oldwood_approach','oldwood_approach',(280,320,536,576)))

def main():
    sheet=Image.new('RGB',(768,560),'#151c19')
    sheet.paste(Image.open(PREVIEWS/'landscape/variation_before.png'),(0,24))
    for column,(name,filename,box) in enumerate(SCENES):
        subprocess.run([sys.executable,str(ROOT/'tools/render_woodland_map.py'),'--map',name],check=True)
        sheet.paste(Image.open(PREVIEWS/f'{filename}.png').crop(box),(column*256,304))
    labels=ImageDraw.Draw(sheet)
    labels.text((8,6),'Before: home paving / Fernwater / Oldwood',fill='white')
    labels.text((8,286),'After: varied wear, ripples and ground cover',fill='white')
    sheet.save(PREVIEWS/'landscape/variation_comparison.png')

if __name__=='__main__':main()
