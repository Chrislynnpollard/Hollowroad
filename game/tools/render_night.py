#!/usr/bin/env python3
"""Preview day/night assets and local light with the actual firmware renderer."""
from pathlib import Path
import subprocess
import tempfile
from PIL import Image, ImageDraw
from render_gathering import read_frame

ROOT=Path(__file__).resolve().parents[1]

def main():
    destination=ROOT/'previews/night';destination.mkdir(parents=True,exist_ok=True)
    scenes=('day','dusk','night','torch_north','torch_east','torch_south','torch_west','campfire','shop','cave','fireblast','cycle_timelapse','camp_evening','camp_coals','torch_walk')
    with tempfile.TemporaryDirectory(prefix='idleatom-night-preview-') as temp:
        work=Path(temp);binary=work/'render'
        subprocess.run(['g++','-std=c++17','-O2',str(ROOT/'tools/render_night.cpp'),'-o',str(binary)],check=True)
        subprocess.run([str(binary),str(work/'frames'),str(work/'save.nvs')],check=True,capture_output=True)
        sheet=Image.new('RGB',(1080,2016),'#18201b');draw=ImageDraw.Draw(sheet)
        for n,scene in enumerate(scenes):
            frames=[read_frame(p) for p in sorted((work/'frames').glob(scene+'_*.rgb565'))]
            large=[im.resize((270,480),Image.Resampling.NEAREST) for im in frames]
            large[0].save(destination/f'{scene}.gif',save_all=True,append_images=large[1:],duration=80,loop=0)
            x=n%4*270;y=n//4*504
            draw.text((x+8,y+6),scene.replace('_',' '),fill='#eed28b')
            sheet.paste(large[10 if scene=='fireblast' else 0],(x,y+24))
            if scene=='cycle_timelapse':
                cycle=Image.new('RGB',(1620,504),'#18201b');labels=ImageDraw.Draw(cycle)
                for column,index in enumerate((0,40,80,120,160,219)):
                    cycle.paste(large[index],(column*270,24))
                    labels.text((column*270+8,6),f'sample {index}',fill='#eed28b')
                cycle.save(destination/'cycle_contact.png')
        sheet.save(destination/'contact.png')
    print(destination)

if __name__=='__main__':main()
