"""Check authored encounter persistence, real kills and resident/SD enemy frames."""
import json
from pathlib import Path
import subprocess
import tempfile
ROOT=Path(__file__).resolve().parents[1];PACK=ROOT/'assets/woodland'
profiles=json.loads((PACK/'maps/tier1_districts.json').read_text())
for name,profile in profiles.items():
    world=json.loads((PACK/f'maps/{name}.json').read_text())
    for entry in profile.get('encounters',[]):
        if entry.get('enemy') in ('thorn_beetle','burrow_crab','mistcap_sprout'):
            assert world['encounter_markers'][entry['slot']]['enemy']==entry['enemy']
with tempfile.TemporaryDirectory(prefix='hr-enemies-') as directory:
    results=[]
    for name,flags in [('resident',[]),('sd',['-DHOLLOWROAD_TEST_SD_ART'])]:
        binary=Path(directory)/name
        subprocess.run(['g++','-std=c++17','-O1',*flags,str(ROOT/'tests/test_woodland_enemies.cpp'),'-o',str(binary)],check=True)
        result=subprocess.run([str(binary)],check=True,capture_output=True,text=True).stdout
        results.append(result)
    assert results[0]==results[1], 'SD and resident sprite payloads differ'
    print(results[0].splitlines()[-1]+'; SD matches resident artwork')
