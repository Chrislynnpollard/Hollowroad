#!/usr/bin/env python3
"""Build a review sheet from actual frontier runtime captures (RGB565 network order)."""
from pathlib import Path
import argparse
import struct
from PIL import Image,ImageDraw
ROOT=Path(__file__).resolve().parents[1]
parser=argparse.ArgumentParser();parser.add_argument('captures',type=Path);args=parser.parse_args()
names=('bracken_verge','mossgate_farmsteads','mossgate_market')
board=Image.new('RGB',(1215,1490),(15,23,22));draw=ImageDraw.Draw(board)
for row,phase in enumerate(('day','night')):
    for col,name in enumerate(names):
        folder=args.captures/f'{name}_{phase}'
        size=tuple(map(int,(folder/'screen-size.txt').read_text().split()))
        image=Image.new('RGB',size)
        image.putdata([(((v>>11)&31)*255//31,((v>>5)&63)*255//63,(v&31)*255//31)
                       for (v,) in struct.iter_unpack('>H',(folder/'screen.rgb565').read_bytes())])
        draw.text((col*405+8,row*745+5),f'{name.replace("_"," ")} / {phase}',fill=(220,210,173))
        board.paste(image.resize((405,720),Image.Resampling.NEAREST),(col*405,row*745+25))
output=ROOT/'assets/woodland/previews/frontier/runtime_day_night.png';board.save(output);print(output)
