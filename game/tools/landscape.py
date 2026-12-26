"""Offline scenic composition shared by the firmware generator and map preview.

Logical road masks, entity slots and harvesting identities are preserved. New
water is selected around existing resource/facility approaches and roads become
bridges wherever they cross it. No runtime generation or SD reads are required.
"""
import json, math
from pathlib import Path
PACK=Path(__file__).resolve().parents[1]/'assets/woodland'
THEMES=('moss','meadow','fen','slate','autumn','farmland','village','ash')
PROFILES=PACK/'maps/landscape_profiles.json'

def profile(name):
    return json.loads(PROFILES.read_text()).get(name)

def cell_hash(x,y,seed):
    """Unsigned hash shared with firmware; does not touch gameplay randomness."""
    value=((x*0x1f123bb5) ^ (y*0x5f356495) ^ (seed*0x9e3779b9)) & 0xffffffff
    value ^= value>>16
    value=(value*0x7feb352d)&0xffffffff
    value ^= value>>15
    return value

def tile_asset(theme,tile,x,y,seed):
    variant=cell_hash(x,y,seed)&3
    return f'landscape_{theme}_{tile:02}'+(f'_v{variant}' if variant else '')


def compose(world, name):
    p=profile(name)
    if not p:return None
    # Authored building additions occupy new prop slots; old resource slots stay
    # in order. The marker makes composition safe to repeat in desktop previews.
    buildings=json.loads((PACK/'maps/building_profiles.json').read_text()).get(name,{})
    if buildings.get('exterior'):
        for o in world['objects']:
            if o.get('landmark')=='old_shelter':o['asset']=buildings['exterior']
    for building in buildings.get('add',[]):
        if any(o.get('building_name')==building['name'] for o in world['objects']):continue
        world['objects'].append({'id':f"prop_{len(world['objects']):03d}",
                                 'asset':building['asset'],'x':building['x'],'y':building['y'],
                                 'building_name':building['name']})
    w=world['width'];h=world['height'];seed=p['seed'];tiles=world['tile_ids']
    result=list(tiles)
    # Large coherent ground patches with sparse small accents, not white noise.
    for y in range(h):
        for x in range(w):
            i=y*w+x
            if 4<=tiles[i]<20:continue
            wave=math.sin((x+seed)*.19)+math.cos((y-seed)*.24)+math.sin((x+y)*.11)
            r=cell_hash(x,y,seed)%101
            result[i]=(24+r%4 if wave>.7 and r<9 else
                       28+r%4 if wave<-.8 and r<12 else (0 if r<60 else 1+r%3))
            if tiles[i]>=20 and r<40:result[i]=tiles[i]
    if not p.get('water'):return result
    # Reserve all object feet, harvesting approaches, doors and service pads.
    protected=[]
    assets=json.loads((PACK/'assets.json').read_text())['assets']
    for o in world['objects']:
        if o.get('disabled'):continue
        m=assets[o['asset']];pw,ph=m['size'];ax,ay=m['pivot'];x,y=o['x'],o['y']
        if o.get('landmark') or 'rune' in o['asset'] or pw>48 or ph>64:
            protected.append((x-max(24,ax),y-16,x+max(24,pw-ax),y+36))
    for x,y in world['bank_chests']+[[264,256],[264,296],[328,304],[704,64],[584,88],[320,350],[216,184]]:
        protected.append((x-40,y-40,x+40,y+40))
    for e in world['encounter_markers']:
        x,y=e['x'],e['y'];protected.append((x-40,y-40,x+40,y+40))
    def safe(x,y):
        return not any(x+12>a and x-12<c and y+12>b and y-12<d for a,b,c,d in protected)
    water=set()
    for y in range(3,h-3):
        for x in range(3,w-3):
            px,py=x*16+8,y*16+8
            wet=False
            for feature in p['water']:
                if feature['kind']=='stream':
                    center=feature['x']+26*math.sin(py/93+seed)+12*math.sin(py/41)
                    wet|=abs(px-center)<feature['width']
                else:
                    cx,cy,rx,ry=feature['ellipse']
                    wet|=((px-cx)/rx)**2+((py-cy)/ry)**2 < 1+.12*math.sin((x+y)*.9)
            if wet and safe(px,py):water.add((x,y))
    # Tiny isolated puddles look like tile noise; retain meaningful pools only.
    remaining=set(water)
    while remaining:
        start=next(iter(remaining));todo=[start];component={start};remaining.remove(start)
        for x,y in todo:
            for q in [(x+1,y),(x-1,y),(x,y+1),(x,y-1)]:
                if q in remaining:remaining.remove(q);component.add(q);todo.append(q)
        if len(component)<6:water-=component
    # Keep one tile of dry verge alongside any land road that is not a crossing.
    # A road crossing remains navigable, including its actor-clearance margin.
    for x,y in water:
        i=y*w+x
        if 4<=tiles[i]<20:result[i]=48+(tiles[i]-4)
        else:
            mask=sum(bit for dx,dy,bit in [(0,-1,1),(1,0,2),(0,1,4),(-1,0,8)] if (x+dx,y+dy) not in water)
            result[i]=32+mask
    # Relocate small props to dry verges instead of punching tree-shaped holes
    # through streams. Stable IDs and asset identities retain saved harvest state.
    blocked={(x,y) for x,y in water if not 4<=tiles[y*w+x]<20}
    def dry(px,py):
        return all((tx,ty) not in blocked for ty in range((py-32)//16,(py+40)//16+1)
                   for tx in range((px-24)//16,(px+24)//16+1))
    for o in world['objects']:
        if o.get('disabled') or o.get('landmark') or o.get('building_name') or 'rune' in o['asset'] or dry(o['x'],o['y']):continue
        ox,oy=o['x'],o['y']
        candidates=sorted(((x*16+8,y*16+8) for y in range(3,h-3) for x in range(3,w-3)),
                          key=lambda q:(q[0]-ox)**2+(q[1]-oy)**2)
        for px,py in candidates:
            if not dry(px,py) or not safe(px,py):continue
            if any(4<=tiles[ty*w+tx]<20 for ty in range((py-20)//16,(py+24)//16+1)
                   for tx in range((px-20)//16,(px+20)//16+1)):continue
            if any(not other.get('disabled') and other is not o and
                   (other['x']-px)**2+(other['y']-py)**2<26**2 for other in world['objects']):continue
            o['x'],o['y']=px,py;break
        else:raise ValueError(f"{name}: cannot relocate {o['id']} safely")
    return result

def visual_tree(asset,x,y,seed):
    for n,family in enumerate(('tree_dead','fir_sparse','birch_sapling','fir_dense')):
        if asset==family or asset in (family+'_a',family+'_b'):
            choice=(x//16+y//16*3+seed)%5
            if choice>=3:return f'landscape_tree_{n}_{choice-3}'
    return asset


def building_collisions(world, assets):
    """Absolute footprints for additions to the home map's legacy shape list."""
    shapes=[]
    for obj in world['objects']:
        if not obj.get('building_name'):continue
        meta=assets[obj['asset']];shape=meta.get('collision')
        if not shape:continue
        ox,oy=obj['x']-meta['pivot'][0],obj['y']-meta['pivot'][1]
        if shape['shape']=='rect':
            x,y,w,h=shape['rect'];shapes.append({'shape':'rect','rect':[x+ox,y+oy,w,h]})
        else:
            x,y=shape['center'];shapes.append({'shape':'ellipse','center':[x+ox,y+oy],'radii':shape['radii']})
    return shapes
