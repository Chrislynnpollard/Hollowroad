#!/usr/bin/env python3
"""Report authored enemy bands and habitats without changing maps.

Levels are base encounters, before the optional Rune Keeper variant. The runtime
suite separately verifies spawns, special encounters and sprite dispatch.
"""
import json
from collections import Counter
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
PACK=ROOT/'assets/woodland'

def audit():
    definitions=json.loads((PACK/'enemy_definitions.json').read_text())
    rows=[]
    for tier,filename in [(1,'tier1_districts'),(2,'tier2_districts'),(3,'tier3_ring')]:
        for name,profile in json.loads((PACK/f'maps/{filename}.json').read_text()).items():
            world=json.loads((PACK/f'maps/{name}.json').read_text())
            encounters=[]
            for slot,entry in enumerate(world['encounter_markers']):
                boss=definitions[entry['enemy']]['boss']
                level=min(30,(10 if boss else slot+1)+entry.get('level_bonus',0))
                encounters.append(dict(slot=slot,enemy=entry['enemy'],level=level,boss=boss,
                                       x=entry['x'],y=entry['y']))
            rows.append(dict(map=name,chunk=world['chunk'],tier=tier,theme=profile.get('theme'),
                             encounters=encounters))
    return rows

if __name__=='__main__':
    rows=audit()
    target=PACK/'previews/enemy_distribution.json'
    target.write_text(json.dumps(rows,indent=2)+'\n')
    for tier in (1,2,3):
        encounters=[e for r in rows if r['tier']==tier for e in r['encounters']]
        levels=sorted({e['level'] for e in encounters})
        print(f'T{tier}: levels {levels}; '+str(dict(Counter(e['enemy'] for e in encounters))))
    levels={e['level'] for r in rows for e in r['encounters']}
    print('Missing base levels 1–30:',sorted(set(range(1,31))-levels))
    print(target)
