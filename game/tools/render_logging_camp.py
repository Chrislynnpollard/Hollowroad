#!/usr/bin/env python3
"""Capture Deadfall Yard before/after the tested autonomous encounter (host only)."""
import json
from pathlib import Path
import subprocess
import tempfile
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[1]


def rgb(color):
    return ((color >> 11)*255//31, ((color >> 5)&63)*255//63, (color&31)*255//31)


def main():
    output=ROOT/'assets/woodland/previews/deadfall_yard.png'
    with tempfile.TemporaryDirectory(prefix='idleatom-deadfall-preview-') as temporary:
        work=Path(temporary)
        binary=work/'test'
        subprocess.run(['g++','-std=c++17','-O2',str(ROOT/'tests/test_logging_camp_runtime.cpp'),'-o',str(binary)],check=True)
        args=[str(binary),str(work/'frames'),str(work/'save.nvs')]
        subprocess.run(args,check=True,capture_output=True)
        subprocess.run(args+['restore'],check=True,capture_output=True)
        sheet=Image.new('RGB',(810,750),'#18201b')
        labels=ImageDraw.Draw(sheet)
        for column,(stage,label) in enumerate((('guarded','Deadfall Yard: Briar Jack'),('recovered',"The foreman's paybox recovered"))):
            raw=(work/'frames'/f'{stage}.rgb565').read_bytes()
            frame=Image.new('RGB',(135,240))
            frame.putdata([rgb(int.from_bytes(raw[i:i+2],'big')) for i in range(0,len(raw),2)])
            # Simulator text uses separate commands; overlay at native size.
            draw=ImageDraw.Draw(frame)
            font=ImageFont.load_default(size=8)
            for text in json.loads((work/'frames'/f'{stage}-text.json').read_text()):
                draw.text((text['x'],text['y']),text['text'],font=font,fill=rgb(text['color']))
            sheet.paste(frame.resize((405,720),Image.Resampling.NEAREST),(column*405,30))
            labels.text((column*405+8,8),label,fill='#eed28b')
        sheet.save(output)
        print(output)


if __name__=='__main__':
    main()
