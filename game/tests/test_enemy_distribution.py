"""Encounter progression, habitat and source rebuild regression checks."""
from pathlib import Path
import contextlib,io,json,shutil,subprocess,sys,tempfile
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT/'tools'))
from audit_encounters import audit
from world_builder_data import apply_encounter_overrides
import build_tier2_maps as uplands
import build_frontier_maps as frontier
rows=audit();levels={e['level'] for r in rows for e in r['encounters']}
assert levels==set(range(1,31))
for row in rows:
    if row['tier']<2:continue
    species={e['enemy'] for e in row['encounters']}
    assert len(species)>=4
    if row['theme'] not in ('wetland','spring_hollow'):assert 'mossback_toad' not in species
    if row['theme']=='wetland':assert {'mossback_toad','burrow_crab','mistcap_sprout'}<=species
    if row['theme'] in ('dry_meadow','farm'):assert {'bristle_boar','carrion_hawk'}<=species
with tempfile.TemporaryDirectory(prefix='hr-distribution-') as directory:
    temp=Path(directory);pack=temp/'assets/woodland';maps=pack/'maps'
    shutil.copytree(ROOT/'assets/woodland/maps',maps)
    # Rebuild source maps in isolation: decorative passes must not erase authored enemies.
    uplands.PACK=pack;uplands.LAYOUTS=maps/'tier2_districts.json'
    frontier.PACK=pack;frontier.MAPS=maps;frontier.PROFILE=maps/'frontier_districts.json';frontier.RING=maps/'tier3_ring.json'
    with contextlib.redirect_stdout(io.StringIO()):
        uplands.build_maps();frontier.build()
    for row in rows:
        actual=json.loads((maps/(row['map']+'.json')).read_text())['encounter_markers']
        expected=json.loads((ROOT/'assets/woodland/maps'/(row['map']+'.json')).read_text())['encounter_markers']
        assert actual==expected,row['map']
    binary=temp/'runtime'
    subprocess.run(['g++','-std=c++17','-O1',str(ROOT/'tests/test_enemy_distribution.cpp'),'-o',str(binary)],check=True)
    subprocess.run([str(binary)],check=True)
print('PASS: authored levels 1–30, habitat mixes and map-generator round trips')
