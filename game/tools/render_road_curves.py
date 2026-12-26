#!/usr/bin/env python3
"""Show all four road bends connected to straight tiles in four regional styles."""
from pathlib import Path
from PIL import Image, ImageDraw

PACK = Path(__file__).resolve().parents[1] / 'assets/woodland'

def main():
    sheet = Image.new('RGB', (768, 224), '#151c19')
    labels = ImageDraw.Draw(sheet)
    for i, theme in enumerate(('moss', 'autumn', 'village', 'slate')):
        labels.text((i*192+8, 8), theme, fill='white')
        for y, row in enumerate(((10,14,16), (9,0,9), (7,14,13))):
            for x, tile in enumerate(row):
                image = Image.open(PACK/f'sprites/landscape_{theme}_{tile:02}.png')
                sheet.paste(image.resize((64,64), Image.Resampling.NEAREST),
                            (i*192+x*64, 32+y*64))
    sheet.save(PACK/'previews/landscape/road_curves.png')

if __name__ == '__main__':
    main()
