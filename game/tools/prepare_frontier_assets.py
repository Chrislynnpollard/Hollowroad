#!/usr/bin/env python3
"""Prepare generated frontier art as native woodland-palette production assets."""
from __future__ import annotations
import json
from pathlib import Path
from PIL import Image, ImageDraw
from prepare_tier2_terrain_assets import road_at

ROOT=Path(__file__).resolve().parents[1];PACK=ROOT/'assets/woodland';SOURCE=PACK/'source/frontier'
DIRECTIONS=('south','west','east','north');STATES=('idle','walk','attack')
WOODLAND=(
 ('fungus_log',(48,32)),('fungus_stump',(32,40)),('berry_bramble',(32,32)),('cattails',(24,40)),
 ('trail_marker',(24,40)),('stone_cairn',(24,40)),('abandoned_bedroll',(32,24)),('broken_wheel',(32,32)),
 ('moss_wall',(48,32)),('root_burrow',(32,32)),('stone_pool',(48,32)),('fern_boulder',(32,32)),
 ('hunters_leanto',(56,48)),('stacked_firewood',(40,40)),('ground_nest',(24,20)),('wicker_trap',(32,24)))
HAMLET=(
 ('slate_cottage',(80,64)),('thatch_cottage',(72,64)),('wayside_inn',(96,72)),('open_smithy',(96,64)),
 ('market_stall',(56,48)),('handcart',(56,40)),('village_well',(40,48)),('palisade_gate',(72,56)),
 ('rustic_fence',(48,24)),('kitchen_garden',(48,32)),('haystack',(40,48)),('notice_board',(32,40)),
 ('barrel_crate',(32,32)),('grain_sacks',(32,24)),('milestone',(24,32)),('lantern_post',(24,48)))
LOOT=(('toad_skin','mossback_toad',4),('venom_bladder','mossback_toad',6),('tawny_caps','mossback_toad',3),('frog_bone_charm','mossback_toad',8),
      ('ragged_scarf','hedge_scavenger',4),('leather_scraps','hedge_scavenger',5),('copper_ring','hedge_scavenger',8),('stolen_purse','hedge_scavenger',10),
      ('rat_claws','wood_rat',2),('coarse_whiskers','wood_rat',2),('rune_splinter','rune_keeper',7),('dark_resin','rune_keeper',5))
QUARRY=(('mine_entrance',(112,80)),('quarry_crane',(96,80)),('broken_ore_cart',(64,48)),
        ('copper_outcrop',(56,48)),('cut_stone_stack',(64,48)),('foreman_board',(56,56)))
PROGRESSION_ICONS=(
    ('steel_sword',0,0),('reinforced_bow',1,0),('elder_staff',2,0),('steel_shield',3,0),
    ('knight_sword',0,1),('yew_bow',1,1),('teal_staff',2,1),('tower_shield',3,1),
    ('runed_sword',0,2),('war_bow',1,2),('archmage_staff',2,2),('runed_shield',3,2))
STARTER_EQUIPMENT=('club','sling','carved_staff','bark_buckler')
CONSUMABLES=('trail_bread','hearty_stew','greater_health_potion','focus_tonic')


def main():
    manifest=json.loads((PACK/'assets.json').read_text());index=json.loads((PACK/'rgb565/index.json').read_text())
    for stale in ('equip_club','equip_sling','equip_carved_staff','equip_bark_buckler'):
        manifest['assets'].pop(stale,None);index['assets'].pop(stale,None)
    palette=[tuple(bytes.fromhex(c[1:])) for c in json.loads((PACK/'palette.json').read_text())['colors']]
    nearest={}
    cuts=json.loads((SOURCE/'slicing.json').read_text())
    def export(name,image,size,pivot,**metadata):
        if image.size!=size:raise ValueError((name,image.size,size))
        ids=[]
        for r,g,b,a in image.getdata():
            key=(r,g,b)
            if a<96:ids.append(0);continue
            if key not in nearest:nearest[key]=min(range(1,64),key=lambda i:sum((c-v)**2 for c,v in zip(key,palette[i])))
            ids.append(nearest[key])
        native=Image.new('RGBA',size);native.putdata([palette[i]+(255 if i else 0,) for i in ids])
        native.save(PACK/'sprites'/f'{name}.png');(PACK/'rgb565'/f'{name}.idx8').write_bytes(bytes(ids))
        manifest['assets'][name]={'file':f'sprites/{name}.png','size':list(size),'pivot':list(pivot),'sort_mode':'foot_y',**metadata}
        index['assets'][name]={'file':f'{name}.idx8','width':size[0],'height':size[1],'bytes':len(ids)}
        return native
    def cell(sheet,column,row,columns,rows,size,recipe=None):
        if recipe:
            xs=recipe['columns'];ys=recipe['rows'];box=(xs[column],ys[row],xs[column+1],ys[row+1])
        else:box=(column*sheet.width//columns,row*sheet.height//rows,(column+1)*sheet.width//columns,(row+1)*sheet.height//rows)
        image=sheet.crop(box)
        alpha=image.getchannel('A').point(lambda a:255 if a>=96 else 0)
        bounds=alpha.getbbox()
        if not bounds:raise ValueError(('empty source cell',column,row))
        image=image.crop(bounds);image.thumbnail((size[0]-2,size[1]-3),Image.Resampling.NEAREST)
        out=Image.new('RGBA',size);out.alpha_composite(image,((size[0]-image.width)//2,size[1]-2-image.height))
        return out
    previews=PACK/'previews/frontier';previews.mkdir(exist_ok=True)
    for enemy in ('mossback_toad','hedge_scavenger'):
        sheet=Image.open(SOURCE/f'{enemy}_source.png').convert('RGBA');board=Image.new('RGBA',(128,96),palette[36]+(255,))
        for row,state in enumerate(STATES):
            for col,direction in enumerate(DIRECTIONS):
                image=cell(sheet,col,row,4,3,(32,32))
                native=export(f'{enemy}_{direction}_{state}',image,(32,32),(16,30),kind='enemy',enemy=enemy,region='frontier',direction=direction,state=state,source=f'source/frontier/{enemy}_source.png')
                board.alpha_composite(native,(col*32,row*32))
        board.resize((640,480),Image.Resampling.NEAREST).save(previews/f'{enemy}_5x.png')
        for col,direction in enumerate(DIRECTIONS):
            frames=[board.crop((col*32,row*32,(col+1)*32,(row+1)*32)).resize((160,160),Image.Resampling.NEAREST) for row in (0,1,0,2,0)]
            frames[0].save(previews/f'{enemy}_{direction}.gif',save_all=True,append_images=frames[1:],duration=[400,240,400,180,400],loop=0)
    for family,filename,entries in (('woodland','woodland_details_source.png',WOODLAND),('hamlet','hamlet_props_source.png',HAMLET)):
        sheet=Image.open(SOURCE/filename).convert('RGBA');board=Image.new('RGB',(480,408),'#18201b');draw=ImageDraw.Draw(board)
        for n,(name,size) in enumerate(entries):
            image=cell(sheet,n%4,n//4,4,4,size,cuts[filename]);metadata={}
            if family=='hamlet' and n<4:metadata['collision']={'shape':'rect','rect':[7,size[1]-23,size[0]-14,20]}
            elif name not in ('palisade_gate','kitchen_garden','stone_pool','ground_nest','abandoned_bedroll','cattails'):
                metadata['collision']={'shape':'ellipse','center':[size[0]//2,size[1]-6],'radii':[min(6,size[0]//3),3]}
            native=export(f'frontier_{name}',image,size,(size[0]//2,size[1]-2),kind='prop',region=family,source=f'source/frontier/{filename}',**metadata)
            x=n%4*120;y=n//4*102;board.paste(native,(x+(120-size[0])//2,y+78-size[1]),native);draw.text((x+3,y+83),name,fill='#eed28b')
        board.resize((960,816),Image.Resampling.NEAREST).save(previews/f'{family}_props_2x.png')
    landmark_sheet=Image.open(SOURCE/'mossgate_landmarks_source.png').convert('RGBA')
    landmark_cuts={'columns':[0,landmark_sheet.width//2,landmark_sheet.width],
                   'rows':[0,round(landmark_sheet.height*.532),landmark_sheet.height]}
    board=Image.new('RGBA',(128,128),palette[36]+(255,))
    for n,(name,size) in enumerate((('wayfarer_monument',(64,64)),('town_banner',(40,48)),('inn_sign',(24,40)),('flower_planter',(48,24)))):
        native=export('mossgate_'+name,cell(landmark_sheet,n%2,n//2,2,2,size,landmark_cuts),size,(size[0]//2,size[1]-2),kind='prop',region='mossgate',source='source/frontier/mossgate_landmarks_source.png',collision={'shape':'ellipse','center':[size[0]//2,size[1]-5],'radii':[12 if n==0 else 5,3]})
        board.alpha_composite(native,(n%2*64+(64-size[0])//2,n//2*64+64-size[1]))
    board.resize((640,640),Image.Resampling.NEAREST).save(previews/'mossgate_landmarks_5x.png')
    bank=export('frontier_bank',cell(Image.open(SOURCE/'bank_source.png').convert('RGBA'),0,0,1,1,(96,80)),(96,80),(48,78),kind='prop',region='hamlet',source='source/frontier/bank_source.png',collision={'shape':'rect','rect':[10,57,76,20]})
    bank.resize((576,480),Image.Resampling.NEAREST).save(previews/'bank_exterior_6x.png')
    quarry_sheet=Image.open(SOURCE/'old_quarry_source.png').convert('RGBA')
    quarry_board=Image.new('RGBA',(336,160),palette[36]+(255,))
    for n,(name,size) in enumerate(QUARRY):
        metadata={'collision':{'shape':'ellipse','center':[size[0]//2,size[1]-6],
                               'radii':[min(16,size[0]//3),4]}}
        if name=='mine_entrance':metadata['collision']={'shape':'rect','rect':[9,size[1]-25,size[0]-18,22]}
        if name=='copper_outcrop':metadata['kind']='forage'
        native=export('quarry_'+name,cell(quarry_sheet,n%3,n//3,3,2,size),size,
                      (size[0]//2,size[1]-2),kind=metadata.pop('kind','prop'),region='quarry',
                      source='source/frontier/old_quarry_source.png',**metadata)
        x=n%3*112;y=n//3*80
        quarry_board.alpha_composite(native,(x+(112-size[0])//2,y+80-size[1]))
    quarry_board.resize((1008,480),Image.Resampling.NEAREST).save(previews/'old_quarry_props_3x.png')
    equipment_sheet=Image.open(SOURCE/'progression_equipment_icons_source.png').convert('RGBA')
    equipment_board=Image.new('RGBA',(64,48),palette[36]+(255,))
    for name,column,row in PROGRESSION_ICONS:
        native=export('item_'+name,cell(equipment_sheet,column,row,4,3,(16,16)),(16,16),(8,14),
                      kind='item',region='progression',source='source/frontier/progression_equipment_icons_source.png')
        equipment_board.alpha_composite(native,(column*16,row*16))
    equipment_board.resize((512,384),Image.Resampling.NEAREST).save(previews/'progression_equipment_icons_8x.png')
    starter_sheet=Image.open(SOURCE/'starter_equipment_source.png').convert('RGBA')
    starter_board=Image.new('RGBA',(64,32),palette[36]+(255,))
    for column,name in enumerate(STARTER_EQUIPMENT):
        icon=export('item_'+name,cell(starter_sheet,column,0,4,2,(16,16)),(16,16),(8,14),
                    kind='item',region='starter',source='source/frontier/starter_equipment_source.png')
        category='shield' if name=='bark_buckler' else 'bow' if name=='sling' else 'staff' if name=='carved_staff' else 'sword'
        equip=export('equip_'+category+'_'+name,cell(starter_sheet,column,1,4,2,(16,16)),(16,16),(8,14),
                     kind='equipment',category=category,
                     source='source/frontier/starter_equipment_source.png')
        starter_board.alpha_composite(icon,(column*16,0));starter_board.alpha_composite(equip,(column*16,16))
    starter_board.resize((512,256),Image.Resampling.NEAREST).save(previews/'starter_equipment_8x.png')
    consumable_sheet=Image.open(SOURCE/'consumables_source.png').convert('RGBA')
    consumable_board=Image.new('RGBA',(64,16),palette[36]+(255,))
    for column,name in enumerate(CONSUMABLES):
        native=export('item_'+name,cell(consumable_sheet,column,0,4,1,(16,16)),(16,16),(8,14),
                      kind='item',region='consumable',source='source/frontier/consumables_source.png')
        consumable_board.alpha_composite(native,(column*16,0))
    consumable_board.resize((512,128),Image.Resampling.NEAREST).save(previews/'consumables_8x.png')
    sheet=Image.open(SOURCE/'frontier_loot_source.png').convert('RGBA');board=Image.new('RGBA',(80,60),palette[36]+(255,))
    for n,(name,enemy,value) in enumerate(LOOT):
        native=export(f'frontier_loot_{name}',cell(sheet,n%4,n//4,4,3,(20,20)),(20,20),(10,18),kind='material',region='frontier',source_enemy=enemy,sale_price=value,source='source/frontier/frontier_loot_source.png')
        board.alpha_composite(native,(n%4*20,n//4*20))
    board.resize((640,480),Image.Resampling.NEAREST).save(previews/'loot_8x.png')
    # Texture samples supply the actual pixels. Native road masks retain shared 4..11 mouths.
    source=Image.open(SOURCE/'hamlet_ground_source.png').convert('RGBA')
    textures=[source.crop((c*source.width//4,r*source.height//2,(c+1)*source.width//4,(r+1)*source.height//2)).resize((16,16),Image.Resampling.NEAREST) for r in range(2) for c in range(4)]
    # Tier-2 edge green provides a continuous perimeter into the frontier.
    upland=(PACK/'rgb565/tier2_tile_00.idx8').read_bytes();grass=palette[upland[0]]+(255,)
    meadow=Image.new('RGBA',(16,16));meadow.putdata([palette[p]+(255,) for p in upland])
    textures[0]=meadow
    for stage in ('verge','farms','hamlet'):
        road=1 if stage=='verge' else 6 if stage=='farms' else 2
        board=Image.new('RGBA',(96,64))
        for number in range(24):
            material=0 if number<4 else 4 if number==20 else 6 if number==21 else 5 if number==22 else 3
            image=textures[material].copy()
            if 4<=number<20:
                image=textures[0].copy();mask=number-4
                for y in range(16):
                    for x in range(16):
                        image.putpixel((x,y),textures[road].getpixel((x,y)) if road_at(mask,x,y) else textures[0].getpixel((x,y)))
            elif number<4:
                # Quiet identical perimeter prevents grass seams between neighboring variants.
                if number:image=image.transpose((Image.Transpose.FLIP_LEFT_RIGHT,Image.Transpose.FLIP_TOP_BOTTOM,Image.Transpose.ROTATE_180)[number-1])
            native=export(f'tier3_{stage}_tile_{number:02}',image,(16,16),(0,0),kind='tile',region='tier3',terrain_stage=stage,source='source/frontier/hamlet_ground_source.png')
            board.alpha_composite(native,(number%6*16,number//6*16))
        board.resize((576,384),Image.Resampling.NEAREST).save(previews/f'{stage}_tiles_6x.png')
    (PACK/'assets.json').write_text(json.dumps(manifest,indent=2)+'\n');(PACK/'rgb565/index.json').write_text(json.dumps(index,indent=2)+'\n')
    (SOURCE/'loot_catalog.json').write_text(json.dumps([{'asset':'frontier_loot_'+name,'enemy':enemy,'sale_price':price} for name,enemy,price in LOOT],indent=2)+'\n')
    print('Prepared 24 enemy frames, 38 props/buildings plus the bank exterior and four Mossgate landmarks, 28 item icons, and 72 transition terrain tiles.')

if __name__=='__main__':main()
