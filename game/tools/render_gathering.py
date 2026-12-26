#!/usr/bin/env python3
"""Export animated previews of the shared C++ gathering renderer."""
from pathlib import Path
import subprocess
import tempfile
from PIL import Image, ImageDraw

ROOT=Path(__file__).resolve().parents[1]


def read_frame(path):
    data=path.read_bytes()
    image=Image.new('RGB',(135,240))
    colors=[int.from_bytes(data[i:i+2],'big') for i in range(0,len(data),2)]
    image.putdata([((c>>11)*255//31,((c>>5)&63)*255//63,(c&31)*255//31) for c in colors])
    return image


def main():
    destination=ROOT/'assets/woodland/previews/gathering'
    destination.mkdir(parents=True,exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='idleatom-gather-preview-') as temporary:
        work=Path(temporary); binary=work/'test'
        subprocess.run(['g++','-std=c++17','-O2',str(ROOT/'tests/test_gathering_runtime.cpp'),'-o',str(binary)],check=True)
        subprocess.run([str(binary),str(work/'frames'),str(work/'save.nvs')],check=True,capture_output=True)
        contact=Image.new('RGB',(1080,1032),'#18201b'); draw=ImageDraw.Draw(contact)
        for row,(stage,title,indices) in enumerate((
                ('woodcut','Foreman axe: windup, impact, falling tree, stump',(0,3,86,96)),
                ('forage','Gathering: reach, crouch, leaves, stand',(0,3,7,12)),
                ('mining','Runestone: cast, impact sparks, fragments, settle',(0,3,7,12)))):
            frames=[read_frame(p) for p in sorted((work/'frames').glob(stage+'_*.rgb565'))]
            large=[im.resize((405,720),Image.Resampling.NEAREST) for im in frames]
            durations=[40]*len(large); durations[-1]=600
            large[0].save(destination/(stage+'.gif'),save_all=True,append_images=large[1:],duration=durations,loop=0)
            draw.text((8,row*344+6),title,fill='#eed28b')
            for col,index in enumerate(indices):
                crop=frames[index].crop((0,40,135,200)).resize((270,320),Image.Resampling.NEAREST)
                contact.paste(crop,(col*270,row*344+24))
        contact.save(destination/'contact.png')
    print(destination)


if __name__=='__main__':
    main()
