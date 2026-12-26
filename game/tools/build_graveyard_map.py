#!/usr/bin/env python3
"""Build Hollowrest's authored burial field; retain the normal exterior facilities."""
import copy
import json
from pathlib import Path
from world_builder_data import apply_prop_overrides, apply_tile_overrides, apply_encounter_overrides

PACK=Path(__file__).resolve().parents[1]/'assets/woodland'

def build():
    world=copy.deepcopy(json.loads((PACK/'maps/woodland_field.json').read_text()))
    world.update(zone_name='hollowrest_graveyard',chunk=[0,-4],terrain_set='woodland',
                 notes='Hollowrest: peaceful daylight; keeper closes the north gate at night. Eight possible graves, at most three rising or active revenants. Wide loops and an exterior bypass.')
    # This standalone source builder owns this map, not the ring dressing passes.
    objects=[]
    def add(asset,x,y,landmark=None):
        prop=dict(id=f'prop_{len(objects):03}',asset=asset,x=x,y=y)
        if landmark:prop['landmark']=landmark
        objects.append(prop)
    add('cabin_ruined',264,239,'old_shelter')
    add('campfire_cold',216,302,'cold_camp')
    add('signpost',240,296,'hollowrest_gate')
    add('frontier_thatch_cottage',176,300,'keepers_shack')
    for x,y,label in [(552,112,'hollowrest_memorial'),
                      (672,280,'east_camp'),(136,432,'old_burials'),(616,432,'forgotten_names'),
                      (136,624,'west_burials'),(616,624,'east_burials')]:
        add('graveyard_cross' if y>320 else 'signpost',x,y,label)
    # 640 x 368 enclosed grounds. The only opening is the 64px north gate.
    for x in range(80,704,32):
        if not 256<x<320:add('graveyard_fence_h',x,336)
        add('graveyard_fence_h',x,704)
    for y in [*range(368,705,32),704]:
        add('graveyard_fence_v',64,y);add('graveyard_fence_v',704,y)
    add('graveyard_gate_open',288,336)
    # Graves sit off 32px-wide loops; no one-cell alleys or dead ends.
    for y in (400,464,560,624):
        for x in (128,192,352,416,512,576,640):
            if (x,y) not in ((128,464),(640,624)):
                add('graveyard_cross' if (x+y)//16%3==0 else 'graveyard_headstone',x,y)
    for x,y in ((96,48),(176,72),(400,64),(480,80),(608,56),(48,240),(736,256)):
        add('tree_dead',x,y)
    for x,y in ((208,432),(384,448),(608,528),(160,592),(384,608),(608,656)):
        add('tree_dead',x,y)
    world['objects']=objects
    world['bank_chests']=[[288,284]]
    # Roads bypass the locked field on its east side, so other chunks stay reachable.
    roads=set()
    def route(points):
        for (ax,ay),(bx,by) in zip(points,points[1:]):
            assert ax==bx or ay==by
            roads.update((x,y) for y in range(min(ay,by),max(ay,by)+1) for x in range(min(ax,bx),max(ax,bx)+1))
    route([(17,0),(17,18),(45,18),(45,46),(17,46),(17,47)])
    route([(0,10),(47,10)]);route([(17,18),(17,42)])
    for y in (23,31,42):route([(5,y),(42,y)])
    for x in (5,17,28,42):route([(x,23),(x,42)])
    tiles=[0]*2304
    for x,y in roads:
        mask=sum(bit for dx,dy,bit in ((0,-1,1),(1,0,2),(0,1,4),(-1,0,8)) if (x+dx,y+dy) in roads)
        if y==0:mask|=1
        if y==47:mask|=4
        if x==0:mask|=8
        if x==47:mask|=2
        tiles[y*48+x]=4+mask
    world['tile_ids']=tiles
    graves=[(128,416),(352,416),(576,416),(192,480),(512,576),(128,640),(352,640),(640,640)]
    for i,(spot,(x,y)) in enumerate(zip(world['encounter_markers'],graves)):
        spot.update(id=f'restless_grave_{i}',enemy='bone_stalker' if i in (1,4,7) else 'grave_revenant',x=x,y=y,
                    activation_radius=48,leash_radius=80,level_bonus=15)
    profile=json.loads((PACK/'maps/graveyard_district.json').read_text())
    apply_prop_overrides(world,profile)
    apply_tile_overrides(world,profile)
    apply_encounter_overrides(world,profile)
    (PACK/'maps/hollowrest_graveyard.json').write_text(json.dumps(world,indent=2)+'\n')
    print(f'Hollowrest: {len(objects)} props, eight level 16–23 graves, one gate, exterior bypass.')

if __name__=='__main__':build()
