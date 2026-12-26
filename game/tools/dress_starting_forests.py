"""Offline, reproducible forest composition; no generation work on the ESP32.

Authored grove/clearing ellipses control the silhouette. Stable prop slots become
spatially separated trunks or disabled tombstones, preserving runtime capacities.
"""
import random


def compose_forest(world, profile):
    from dress_tier1 import bounds, overlaps
    layout = profile.get('forest_layout')
    if not layout:
        return
    rng = random.Random(layout['seed'])
    pinned = {p['id'] for p in profile.get('props', [])}
    def tree(p):
        return p['asset'].startswith(('fir_', 'birch_', 'tree_dead', 'gloam_pine')) or p['asset'] == 'gloam_blackwood'
    movable = [p for p in world['objects'] if tree(p) and not p.get('landmark')
               and p['id'] not in pinned and 40 < p['x'] < 728 and 40 < p['y'] < 728]
    slots = {p['id'] for p in movable}
    protected = list(world.get('_discovery_pads', []))
    for i, tile in enumerate(world['tile_ids']):
        if 4 <= tile < 20:
            x,y=i%48*16,i//48*16
            protected.append((x-6,y-6,x+22,y+22))
    for x,y in world['bank_chests'] + [[328,284],[264,280],[584,88]]:
        protected.append((x-40,y-40,x+40,y+48))
    for e in world['encounter_markers']:
        x,y=e['x'],e['y'];protected.append((x-24,y-24,x+24,y+24))
    for p in world['objects']:
        if p['id'] in slots or p.get('disabled'):continue
        box=bounds(p,12)
        if box:protected.append(box)
        # Reserve standing room at every existing resource and landmark.
        x,y=p['x'],p['y']
        protected.append((x-18,y-10,x+18,y+44))
    def distance(x,y,ellipse):
        cx,cy,rx,ry=ellipse
        return ((x-cx)/rx)**2+((y-cy)/ry)**2
    candidates=[]
    for y in range(64,705,16):
        for x in range(64,705,16):
            xj,yj=x+rng.randrange(-6,7),y+rng.randrange(-6,7)
            if any(distance(xj,yj,c)<1 for c in layout['clearings']):continue
            if any(overlaps((xj-12,yj-10,xj+12,yj+14),b) for b in protected):continue
            grove=min(distance(xj,yj,g) for g in layout['groves'])
            candidates.append((grove+rng.random()*.65,xj,yj))
    candidates.sort()
    selected=[]
    for candidate in candidates:
        _,x,y=candidate
        if any((x-px)**2+(y-py)**2 < 28**2 for _,px,py in selected): continue
        selected.append(candidate)
        if len(selected)==min(layout['trees'],len(movable)): break
    if len(selected)<layout['trees']:
        raise ValueError('not enough forest room: '+str(len(selected)))
    rng.shuffle(selected)
    for i,p in enumerate(movable):
        if i>=len(selected):
            p['disabled']=True
            continue
        _,p['x'],p['y']=selected[i]
        p.pop('disabled',None)
        p['asset']=layout['species'][rng.randrange(len(layout['species']))]
    world['forest_identity']=layout['identity']
