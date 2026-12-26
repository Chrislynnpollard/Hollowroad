#!/usr/bin/env python3
"""Run equipment integration checks and export native directional previews."""
from pathlib import Path
import subprocess,tempfile
from PIL import Image,ImageDraw
from render_bow import read_frame
ROOT=Path(__file__).resolve().parents[1]
DEST=ROOT/'assets/woodland/previews/headgear'
def main():
    DEST.mkdir(parents=True,exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='item-equipment-') as d:
        work=Path(d)
        for name,flags in [('cardputer',['-DCARDPUTER_HOLLOWROAD']),('simulator',[])]:
            binary=work/name
            subprocess.run(['g++','-std=c++17','-O0',*flags,str(ROOT/'tests/test_item_equipment_runtime.cpp'),'-o',str(binary)],check=True)
            subprocess.run([str(binary),str(work/'frames')],check=True)
        sheet=Image.new('RGB',(720,3*210),'#18201b')
        for row,(path,label) in enumerate(zip(sorted((work/'frames').glob('headgear_*.rgb565')),['Ranger hood','Runestitched hood','Iron kettle helm'])):
            native=read_frame(path)
            native.save(DEST/(path.stem+'.png'))
            crop=native.crop((0,30,240,90)).resize((720,180),Image.Resampling.NEAREST)
            sheet.paste(crop,(0,row*210+30));ImageDraw.Draw(sheet).text((8,row*210+8),label,fill='#eed28b')
        sheet.save(DEST/'headgear.png')
    print(DEST)
if __name__=='__main__':main()
