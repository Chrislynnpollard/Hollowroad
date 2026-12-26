#!/usr/bin/env python3
"""Build the complete authored T3 ring and its three-chunk Mossgate approach."""
from __future__ import annotations
import copy
import json
from pathlib import Path
from world_builder_data import apply_encounter_overrides, apply_prop_overrides, apply_tile_overrides

ROOT=Path(__file__).resolve().parents[1];PACK=ROOT/'assets/woodland';MAPS=PACK/'maps'
PROFILE=MAPS/'frontier_districts.json'
RING=MAPS/'tier3_ring.json'

THEME_PROPS={
    'ruins':('frontier_moss_wall','frontier_stone_cairn','frontier_milestone','frontier_broken_wheel'),
    'quarry':('frontier_stone_cairn','frontier_broken_wheel','frontier_barrel_crate','frontier_milestone'),
    'hunters':('frontier_hunters_leanto','frontier_wicker_trap','frontier_abandoned_bedroll','frontier_stacked_firewood'),
    'road':('frontier_trail_marker','frontier_handcart','frontier_barrel_crate','frontier_grain_sacks'),
    'farm':('frontier_kitchen_garden','frontier_haystack','frontier_grain_sacks','frontier_rustic_fence'),
    'wetland':('frontier_cattails','frontier_stone_pool','frontier_fern_boulder','frontier_fungus_log'),
    'heath':('frontier_berry_bramble','frontier_ground_nest','frontier_fern_boulder','frontier_fungus_stump'),
}
GENERIC_DECOR={'boulder_moss','stump','fallen_log','fallen_log_reverse','fallen_log_ne_sw','firewood_logs'}


def dress_existing(world,name):
    # Replace only non-resource decorations, away from borders and authored facilities.
    # Every old prop ID, resource slot, encounter position and road remains intact.
    choices={
      'stump':('frontier_fungus_stump','frontier_ground_nest','frontier_root_burrow'),
      'fallen_log':('frontier_fungus_log','frontier_hunters_leanto'),
      'fallen_log_reverse':('frontier_broken_wheel','frontier_abandoned_bedroll'),
      'firewood_logs':('frontier_stacked_firewood',),
    }
    replacements=sum(p["asset"].startswith("frontier_") for p in world["objects"] if not p.get("landmark"))
    for i,prop in enumerate(world['objects']):
        if not(80<prop['x']<688 and 80<prop['y']<688):continue
        if prop.get('landmark') or prop['asset'] not in choices:continue
        if abs(prop['x']-264)<110 and abs(prop['y']-280)<95:continue
        variants=choices[prop['asset']]
        prop['asset']=variants[(i+sum(map(ord,name)))%len(variants)];replacements+=1
    if world.get('terrain_set','') not in ('tier3_verge','tier3_farms','tier3_hamlet'):
        # Keep boss and Deadfall Warden slots, and retain the fixed encounter levels.
        for slot,enemy in ((1,'mossback_toad'),(4,'hedge_scavenger')):
            world['encounter_markers'][slot]['enemy']=enemy
    world['notes']=world.get('notes','').split(' Frontier art pass:')[0]+f' Frontier art pass: {replacements} non-resource decorations.'
    return world


def inward_chunk(chunk):
    return [max(-2,min(2,chunk[0])),max(-2,min(2,chunk[1]))]


def theme_generic(world,name,profile,seed):
    """Turn an adjacent T2 district into a distinct outer-ring district."""
    world['chunk']=profile['chunk'];world['zone_name']=name
    world['terrain_set']='tier3_'+profile['stage'];world['notes']=profile['notes']
    theme=profile['theme'];choices=THEME_PROPS[theme]
    candidates=[p for p in world['objects'] if (p['asset'].startswith('frontier_') or p['asset'] in GENERIC_DECOR)
                and not p.get('landmark') and 72<p['x']<696 and 72<p['y']<696]
    # Ten authored accents make each district legible while preserving every
    # resource/facility slot and the proven T2 navigation geometry beneath it.
    for index,prop in enumerate(candidates[:10]):
        prop['asset']=choices[(index+seed)%len(choices)]
    for row in range(48):
        for col in range(48):
            offset=row*48+col;tile=world['tile_ids'][offset]
            if 4<=tile<20:continue
            marker=(col*11+row*17+seed*7)%53
            if marker==0:world['tile_ids'][offset]=20
            elif marker==1 and profile['stage']!='verge':world['tile_ids'][offset]=21
    corner=abs(profile['chunk'][0])==abs(profile['chunk'][1])==3
    for index,encounter in enumerate(world['encounter_markers']):
        encounter['enemy']='great_grizzly' if corner and index==7 else ('hedge_scavenger' if index%3==0 else 'mossback_toad' if index%3==1 else 'wood_rat')
        encounter['level_bonus']=15 if corner and index==7 else 12
    apply_prop_overrides(world,profile)
    apply_tile_overrides(world,profile)
    apply_encounter_overrides(world,profile)
    dress_existing(world,name)
    return world


def build():
    detailed=json.loads(PROFILE.read_text());profiles=json.loads(RING.read_text())
    expected={(x,y) for x in range(-3,4) for y in range(-3,4) if max(abs(x),abs(y))==3}
    if len(profiles)!=24 or {tuple(p['chunk']) for p in profiles.values()}!=expected:
        raise ValueError('T3 must cover the twenty-four unique third-ring chunks')
    if set(detailed)!={name for name,p in profiles.items() if p.get('detailed')}:
        raise ValueError('detailed frontier profiles must match ring catalog')
    tier2=json.loads((MAPS/'tier2_districts.json').read_text())
    tier2_by_chunk={tuple(profile['chunk']):name for name,profile in tier2.items()}
    # Rebuild existing maps through their own source pipelines before this final dressing pass.
    for filename in ('tier1_districts.json','tier2_districts.json'):
        for name,profile in json.loads((MAPS/filename).read_text()).items():
            p=MAPS/f'{name}.json';world=json.loads(p.read_text());dress_existing(world,name)
            apply_encounter_overrides(world,profile)
            (MAPS/f'{name}.json').write_text(json.dumps(world,indent=2)+'\n')
    for seed,(name,ring_profile) in enumerate(profiles.items()):
        if name not in detailed:
            source=tier2_by_chunk[tuple(inward_chunk(ring_profile['chunk']))]
            world=copy.deepcopy(json.loads((MAPS/f'{source}.json').read_text()))
            theme_generic(world,name,ring_profile,seed)
            (MAPS/f'{name}.json').write_text(json.dumps(world,indent=2)+'\n')
            print(f'Built {name} at {ring_profile["chunk"]}: {ring_profile["stage"]}.')
            continue
        profile=detailed[name]
        world=copy.deepcopy(json.loads((MAPS/'woodland_field.json').read_text()))
        world['chunk']=profile['chunk'];world['terrain_set']='tier3_'+profile['stage']
        world['notes']=profile['notes']
        # Thin trees locally into useful yards rather than flattening the entire district.
        for prop in world['objects']:
            x,y=prop['x'],prop['y']
            if any(abs(x-cx)<rx and abs(y-cy)<ry for cx,cy,rx,ry in profile['yards']+profile.get('clearings',[])):
                if prop['asset'].startswith(('fir_','tree_dead','birch_','gloam_pine')):
                    prop['disabled']=True
            if prop['asset']=='cabin_ruined':prop['asset']=profile['merchant_exterior']
            if prop.get('landmark')=='gloamwood':prop['landmark']=name
        # New roads use the same 16 direction masks and aligned border mouths.
        for row in range(48):
            for col in range(48):
                tile=world['tile_ids'][row*48+col]
                if 4<=tile<20:continue
                x,y=col*16+8,row*16+8
                if any(abs(x-cx)<rx and abs(y-cy)<ry for cx,cy,rx,ry in profile['yards']):
                    world['tile_ids'][row*48+col]=23 if profile['stage']=='hamlet' else 22
                elif 80<x<688 and 80<y<688 and (col*7+row*11)%29==0:
                    world['tile_ids'][row*48+col]=20 if profile['stage']=='verge' else 21
                elif tile>=20:world['tile_ids'][row*48+col]=tile
        apply_prop_overrides(world,profile)
        world['bank_chests']=[profile['bank_building']['foot']] if 'bank_building' in profile else [[288,284]]
        if 'bank_building' in profile:world['bank_building']=profile['bank_building']
        if 'destination' in profile:world['destination']=profile['destination']
        for i,encounter in enumerate(world['encounter_markers']):
            encounter['enemy']='hedge_scavenger' if i%3==0 else 'mossback_toad' if i%3==1 else 'wood_rat'
            encounter['level_bonus']=12
            if 'encounter_positions' in profile:encounter['x'],encounter['y']=profile['encounter_positions'][i]
        dress_existing(world,name)
        apply_tile_overrides(world,profile)
        apply_encounter_overrides(world,profile)
        (MAPS/f'{name}.json').write_text(json.dumps(world,indent=2)+'\n')
        print(f'Built {name} at {profile["chunk"]}: {profile["stage"]}.')

if __name__=='__main__':build()
