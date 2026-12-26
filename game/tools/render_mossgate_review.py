#!/usr/bin/env python3
"""Review Mossgate's actual runtime views from test_mossgate_runtime captures."""
from pathlib import Path
import argparse,struct
from PIL import Image,ImageDraw
ROOT=Path(__file__).resolve().parents[1]
parser=argparse.ArgumentParser();parser.add_argument('captures',type=Path);args=parser.parse_args()
board=Image.new('RGB',(1215,1500),(15,23,22));draw=ImageDraw.Draw(board)
for row,phase in enumerate(('day','night')):
    for col,scene in enumerate(('gate','square','monument')):
        folder=args.captures/f'{scene}_{phase}'
        image=Image.new('RGB',tuple(map(int,(folder/'screen-size.txt').read_text().split())))
        image.putdata([(((v>>11)&31)*255//31,((v>>5)&63)*255//63,(v&31)*255//31)
                       for (v,) in struct.iter_unpack('>H',(folder/'screen.rgb565').read_bytes())])
        draw.text((col*405+8,row*750+8),f'Mossgate / {scene} / {phase}',fill=(220,210,173))
        board.paste(image.resize((405,720),Image.Resampling.NEAREST),(col*405,row*750+30))
output=ROOT/'assets/woodland/previews/frontier/mossgate_destination.png';board.save(output);print(output)
