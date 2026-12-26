#!/usr/bin/env python3
"""Turn real firmware-rendered tongue test frames into a native-pixel review GIF."""
from pathlib import Path
import argparse,struct
from PIL import Image,ImageDraw
ROOT=Path(__file__).resolve().parents[1]
parser=argparse.ArgumentParser();parser.add_argument('captures',type=Path);args=parser.parse_args()
frames=[];times=[]
for folder in sorted((p for p in args.captures.iterdir() if p.is_dir() and p.name.isdigit()),key=lambda p:int(p.name)):
    image=Image.new('RGB',tuple(map(int,(folder/'screen-size.txt').read_text().split())))
    image.putdata([(((v>>11)&31)*255//31,((v>>5)&63)*255//63,(v&31)*255//31)
                   for (v,) in struct.iter_unpack('>H',(folder/'screen.rgb565').read_bytes())])
    preview=Image.new('RGB',(405,750),(15,23,22));preview.paste(image.resize((405,720),Image.Resampling.NEAREST),(0,30))
    ImageDraw.Draw(preview).text((8,8),f'Mossback Toad / tongue lash / {folder.name} ms',fill=(220,210,173))
    frames.append(preview);times.append(int(folder.name))
output=ROOT/'assets/woodland/previews/frontier/toad_tongue.gif'
frames[0].save(output,save_all=True,append_images=frames[1:],duration=[max(60,b-a) for a,b in zip(times,times[1:])]+[650],loop=0)
board=Image.new('RGB',(405*4,750),(15,23,22))
for i,n in enumerate((2,4,6,8)):board.paste(frames[n],(i*405,0))
board.save(output.with_suffix('.png'));print(output)
