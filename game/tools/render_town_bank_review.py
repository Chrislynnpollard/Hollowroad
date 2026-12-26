#!/usr/bin/env python3
"""Build an exterior/interior review from test_town_bank_runtime captures."""
from pathlib import Path
import argparse,struct
from PIL import Image,ImageDraw
ROOT=Path(__file__).resolve().parents[1]
parser=argparse.ArgumentParser();parser.add_argument('captures',type=Path);args=parser.parse_args()
out=Image.new('RGB',(810,750),(15,23,22));draw=ImageDraw.Draw(out)
for i,name in enumerate(('exterior','interior')):
    folder=args.captures/name
    image=Image.new('RGB',tuple(map(int,(folder/'screen-size.txt').read_text().split())))
    image.putdata([(((v>>11)&31)*255//31,((v>>5)&63)*255//63,(v&31)*255//31)
                   for (v,) in struct.iter_unpack('>H',(folder/'screen.rgb565').read_bytes())])
    draw.text((i*405+8,8),'Mossgate Bank / '+name,fill=(220,210,173))
    out.paste(image.resize((405,720),Image.Resampling.NEAREST),(i*405,30))
output=ROOT/'assets/woodland/previews/frontier/town_bank.png';out.save(output);print(output)
