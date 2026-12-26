"""Exercise the shared firmware lifecycle, geometry, art fallback, and source rebuild."""
import contextlib,io,json,subprocess,sys,tempfile
from pathlib import Path
from PIL import Image,ImageDraw
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT/'tools'))
import build_graveyard_map
source=ROOT/'assets/woodland/maps/hollowrest_graveyard.json'
expected=source.read_bytes()
with contextlib.redirect_stdout(io.StringIO()):build_graveyard_map.build()
assert source.read_bytes()==expected
with tempfile.TemporaryDirectory(prefix='hr-graveyard-') as directory:
    temp=Path(directory)
    for name,flags in [('resident',[]),('sd',['-DHOLLOWROAD_TEST_SD_ART'])]:
        binary=temp/name;out=temp/(name+'-frames')
        subprocess.run(['g++','-std=c++17','-O1',*flags,str(ROOT/'tests/test_graveyard.cpp'),'-o',str(binary)],check=True)
        subprocess.run([str(binary),str(out)],check=True)
    hunter=temp/'hunters'
    subprocess.run(['g++','-std=c++17','-O1',str(ROOT/'tests/test_graveyard_hunters.cpp'),'-o',str(hunter)],check=True)
    subprocess.run([str(hunter)],check=True)
    board=Image.new('RGB',(720,435),'#18201b');draw=ImageDraw.Draw(board)
    for i,name in enumerate(('gate_day','gate_night','grounds_night','rising','keeper_retreat','shack_day','shack_locked')):
        art=Image.open(temp/'resident-frames'/f'{name}.ppm')
        board.paste(art.resize((720,405),Image.Resampling.NEAREST),(0,30))
        draw.rectangle((0,0,720,29),fill='#18201b');draw.text((8,8),name.replace('_',' '),fill='white')
        board.save(ROOT/f'assets/woodland/previews/graveyard/{name}.png')
